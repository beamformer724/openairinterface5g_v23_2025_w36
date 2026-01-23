/*
 * Licensed to the OpenAirInterface (OAI) Software Alliance under one or more
 * contributor license agreements.  See the NOTICE file distributed with
 * this work for additional information regarding copyright ownership.
 * The OpenAirInterface Software Alliance licenses this file to You under
 * the OAI Public License, Version 1.1  (the "License"); you may not use this file
 * except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.openairinterface.org/?page_id=698
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *-------------------------------------------------------------------------------
 * For more information about the OpenAirInterface (OAI) Software Alliance:
 *      contact@openairinterface.org
 */

#include <stdbool.h>
#include <stdint.h>
#include "NR_PCCH-Config.h"
#include "NR_PagingCycle.h"
#include "assertions.h"
#include "NR_MAC_gNB/nr_mac_gNB.h"
#include "NR_MAC_gNB/mac_proto.h"

/** @brief Get paging search space (Type2-PDCCH CSS) from common search space list by pagingSearchSpace ID.
 * TS 38.331 PDCCH-ConfigCommon: pagingSearchSpace is the ID of the search space for paging
 * on the initial DL BWP; if this field is absent, the UE does not receive paging on this BWP
 * (TS 38.213 §10), so we do not schedule PCCH here either. */
static NR_SearchSpace_t *get_paging_search_space(NR_ServingCellConfigCommon_t *scc)
{
  NR_PDCCH_ConfigCommon_t *pdcch = scc->downlinkConfigCommon->initialDownlinkBWP->pdcch_ConfigCommon->choice.setup;
  if (!pdcch->pagingSearchSpace || !pdcch->commonSearchSpaceList)
    return NULL;
  NR_SearchSpaceId_t id = *pdcch->pagingSearchSpace;
  for (int i = 0; i < pdcch->commonSearchSpaceList->list.count; i++) {
    NR_SearchSpace_t *ss = pdcch->commonSearchSpaceList->list.array[i];
    if (ss->searchSpaceId == id)
      return ss;
  }
  return NULL;
}

/** @brief True if (frame, slot) is a Type0-PDCCH monitoring occasion (TS 38.213 Clause 13).
 *
 * Type0-PDCCH CSS carries RMSI (SIB1). When SearchSpaceId = 0 for pagingSearchSpace, TS 38.304
 * requires paging PDCCH monitoring occasions to be the same as for RMSI, so we reuse this check
 * for Ns=1 paging PO slot selection.
 *
 * Loops over all SSB indices (type0_PDCCH_CSS_config[i]); returns true if (frame, slot) is the
 * occasion for any of them. */
static bool is_type0_occasion_paging(gNB_MAC_INST *mac, NR_ServingCellConfigCommon_t *scc, uint16_t frame, uint16_t slot)
{
  DevAssert(mac);
  DevAssert(scc);
  const int L_max = get_max_ssbs(scc);
  for (int i = 0; i < L_max; i++) {
    if (is_type0_occasion(scc, &mac->type0_PDCCH_CSS_config[i], frame, slot))
      return true;
  }
  return false;
}

/** @brief Returns true if (frame, slot) is a paging occasion for a given UE.
 *
 * Implements TS 38.304 §7.1 PF/PO determination and the mapping to PDCCH
 * monitoring occasions based on the configured paging search space.
 *
 * - PF (Paging Frame) condition: (SFN + PF_offset) mod T = (T / N) * (UE_ID mod N)
 * - PO (Paging Occasion) index:  i_s = floor(UE_ID / N) mod Ns
 *   where T, N, Ns and PF_offset are derived from PCCH-Config (SIB1), and
 *   UE_ID is 5G-S-TMSI mod 1024.
 *
 * For SearchSpaceId = 0, Ns is 1 or 2 and this function reuses the Type0-PDCCH
 * (RMSI) timing per TS 38.213 §13 (Type0 CSS) to decide the slot(s) belonging
 * to the PO. For SearchSpaceId != 0 (Type2), the PO is S*X consecutive PDCCH
 * monitoring occasions (MOs); (frame, slot) is a PO if it is a MO
 * of the paging search space and its index within the PF falls in [i_s*S*X,
 * (i_s+1)*S*X - 1]. When configured, firstPDCCH-MonitoringOccasionOfPO
 * supplies the start MO index for PO i_s (otherwise start_mo = i_s*S*X).
 * nrofPDCCH-MonitoringOccasionPerSSB-InPO gives X (MOs per SSB in a PO);
 * if absent, X = 1.
 *
 * @param pcch           PCCH-Config from SIB1 (N, PF_offset, Ns, T)
 * @param frame          System frame number
 * @param slot           Slot index within the frame
 * @param ue_id          UE_ID used in computation of PF/PO (5G-S-TMSI mod 1024)
 * @param mac            pointer to gNB MAC instance
 * @param scc            pointer to ServingCellConfigCommon
 * @return true if (frame, slot) is a paging occasion for ue_id, false otherwise. */
static bool __attribute__((unused))
bool is_paging_occasion(const NR_PCCH_Config_t *pcch,
                        uint16_t frame,
                        uint16_t slot,
                        uint16_t ue_id,
                        gNB_MAC_INST *mac,
                        NR_ServingCellConfigCommon_t *scc)
{
  DevAssert(pcch);
  DevAssert(mac);
  DevAssert(scc);

  /* TS 38.213 §10.1 / TS 38.331: If a UE is not provided pagingSearchSpace for Type2-PDCCH
   * CSS set, the UE does not monitor PDCCH for Type2-PDCCH CSS set on the DL BWP. */
  NR_SearchSpace_t *ss = get_paging_search_space(scc);
  if (ss == NULL) {
    LOG_W(NR_MAC,
          "[gNB %d] No pagingSearchSpace configured for PCCH (frame.slot=%d.%d, UE_ID=%u)\n",
          mac->Mod_id,
          frame,
          slot,
          ue_id);
    return false;
  }

  if (ss->searchSpaceType == NULL || ss->searchSpaceType->present != NR_SearchSpace__searchSpaceType_PR_common) {
    LOG_W(NR_MAC,
          "[gNB %d] Paging search space type not common (id=%ld, frame.slot=%d.%d)\n",
          mac->Mod_id,
          ss->searchSpaceId,
          frame,
          slot);
    return false;
  }

  /* T: default paging cycle, used to derive T in TS 38.304 */
  uint16_t T = 32;
  switch (pcch->defaultPagingCycle) {
    case NR_PagingCycle_rf32:
      T = 32;
      break;
    case NR_PagingCycle_rf64:
      T = 64;
      break;
    case NR_PagingCycle_rf128:
      T = 128;
      break;
    case NR_PagingCycle_rf256:
      T = 256;
      break;
    default:
      break;
  }

  /** N and PF_offset: derived from nAndPagingFrameOffset (TS 38.331 PCCH-Config).
   * N = number of total paging frames in one default DRX cycle T
   * PF_offset = paging frame offset (TS 38.304).
   * Valid N depends on pagingSearchSpace, SS/PBCH block and CORESET multiplexing pattern (TS 38.213),
   * and ssb-periodicityServingCell: this function uses the configured value; validity is enforced
   * when building SIB1 / PCCH-Config. */
  uint16_t N = T;
  uint8_t PF_offset = 0;
  const union NR_PCCH_Config__NR_nAndPagingFrameOffset_u *choice = &pcch->nAndPagingFrameOffset.choice;
  switch (pcch->nAndPagingFrameOffset.present) {
    case NR_PCCH_Config__nAndPagingFrameOffset_PR_oneT:
      N = T;
      PF_offset = 0;
      break;
    case NR_PCCH_Config__nAndPagingFrameOffset_PR_halfT:
      /* PF offset (0..1) */
      N = T / 2;
      PF_offset = choice->halfT;
      break;
    case NR_PCCH_Config__nAndPagingFrameOffset_PR_quarterT:
      /* PF offset (0..3) */
      N = T / 4;
      PF_offset = choice->quarterT;
      break;
    case NR_PCCH_Config__nAndPagingFrameOffset_PR_oneEighthT:
      /* PF offset (0..7) */
      N = T / 8;
      PF_offset = choice->oneEighthT;
      break;
    case NR_PCCH_Config__nAndPagingFrameOffset_PR_oneSixteenthT:
      /* PF offset (0..15) */
      N = T / 16;
      PF_offset = choice->oneSixteenthT;
      break;
    default:
      break;
  }
  DevAssert(N != 0); // spec never yields N=0 for valid PCCH-Config

  /* Ns: number of paging occasions per paging frame (TS 38.331 PCCH-Config). */
  uint8_t Ns;
  switch (pcch->ns) {
    case NR_PCCH_Config__ns_one:
      Ns = 1;
      break;
    case NR_PCCH_Config__ns_two:
      Ns = 2;
      break;
    case NR_PCCH_Config__ns_four:
      Ns = 4;
      break;
    default:
      AssertFatal(0, "invalid ns %ld (spec: one, two, four)\n", pcch->ns);
      break;
  }

  /* Paging frame (PF) according to TS 38.304 §7.1:
   * (SFN + PF_offset) mod T == (T div N) * (UE_ID mod N). */
  uint16_t rhs = (T / N) * (ue_id % N);
  uint16_t lhs = (frame + PF_offset) % T;
  if (lhs != rhs) {
    LOG_D(NR_MAC,
          "[gNB %d] not in PF lhs=%u rhs=%u (frame.slot=%04d.%02d ue_id=%u T=%u N=%u PF_offset=%u)\n",
          mac->Mod_id,
          lhs,
          rhs,
          frame,
          slot,
          ue_id,
          T,
          N,
          PF_offset);
    return false;
  }

  /* Paging occasion index i_s = floor(UE_ID/N) mod Ns; PO lies in the (i_s+1)th part of the PF */
  uint8_t i_s = (ue_id / N) % Ns;
  long ss_id = ss->searchSpaceId;
  LOG_D(NR_MAC,
        "[gNB %d] PO in PF frame.slot=%04d.%02d ue_id=%u i_s=%u ss_id=%ld Ns=%u\n",
        mac->Mod_id,
        frame,
        slot,
        ue_id,
        i_s,
        ss_id,
        Ns);

  /* PO slot within PF (TS 38.304 §7.1) depends on paging search space:
   * - SearchSpaceId = 0: special case, reuse Type0/RMSI monitoring occasions (Ns=1 or 2).
   * - SearchSpaceId != 0 (e.g. 2): Type2 paging timing based on firstPDCCH-MonitoringOccasionOfPO
   *   and nrofPDCCH-MonitoringOccasionPerSSB-InPO. */

  DevAssert(Ns <= 2);
  if (ss_id == 0) {
    /* Ns = 1: one PO from the first PDCCH monitoring occasion (TS 38.304 §7.1). PDCCH monitoring
     * occasions for paging are the same as for RMSI (TS 38.213 Clause 13); first monitoring slot
     * n0 = f(SCS, SS/PBCH index, O, M, N_slot, frame) for pattern 1. We use Type0 occasion check */
    if (Ns == 1)
      return is_type0_occasion_paging(mac, scc, frame, slot);

    /* Ns = 2: PO in first half (i_s = 0) or second half (i_s = 1) of the PF (TS 38.304 §7.1). */
    if (Ns == 2) {
      const int n_slots_frame = mac->frame_structure.numb_slots_frame;
      const uint16_t half = n_slots_frame / 2;
      return (i_s == 0 && slot < half) || (i_s == 1 && slot >= half);
    }
    return false;
  }

  if (ss_id > 0) {
    /* Type2 paging (SearchSpaceId != 0), TS 38.304 §7.1, TS 38.331 PCCH-Config, TS 38.213 §10.1:
     * The (i_s+1)-th PO is S*X consecutive PDCCH monitoring occasions in the PF
     * - S = number of transmitted SSBs (ssb-PositionsInBurst)
     * - X = nrofPDCCH-MonitoringOccasionPerSSB-InPO if present, else 1
     * - firstPDCCH-MonitoringOccasionOfPO: when present, (i_s+1)th entry gives start_mo; when absent,
     *   default is start_mo = i_s*S*X (TS 38.331)
     * - Monitoring occasions are at offset + k*period (search space monitoringSlotPeriodicityAndOffset)
     * - We number MOs in the PF in slot order and check current (frame,slot) lies in [start_mo, end_mo] */
    int period = 0;
    int offset = 0;
    get_monitoring_period_offset(ss, &period, &offset);
    const int n_slots_frame = mac->frame_structure.numb_slots_frame;
    const int frame_start_slot = frame * n_slots_frame;
    const int global_slot = frame_start_slot + slot;
    if ((global_slot - offset) % period != 0)
      return false;

    int S = get_max_ssbs(scc);
    int X = 1;
    if (pcch->ext1 != NULL && pcch->ext1->nrofPDCCH_MonitoringOccasionPerSSB_InPO_r16 != NULL)
      X = *pcch->ext1->nrofPDCCH_MonitoringOccasionPerSSB_InPO_r16;
    int start_mo = i_s * S * X;
    if (pcch->firstPDCCH_MonitoringOccasionOfPO != NULL) {
      const struct NR_PCCH_Config__firstPDCCH_MonitoringOccasionOfPO *po_list = pcch->firstPDCCH_MonitoringOccasionOfPO;
      switch (po_list->present) {
        case NR_PCCH_Config__firstPDCCH_MonitoringOccasionOfPO_PR_sCS120KHZoneT_SCS60KHZhalfT_SCS30KHZquarterT_SCS15KHZoneEighthT: {
          const struct
              NR_PCCH_Config__firstPDCCH_MonitoringOccasionOfPO__sCS120KHZoneT_SCS60KHZhalfT_SCS30KHZquarterT_SCS15KHZoneEighthT
                  *seq = po_list->choice.sCS120KHZoneT_SCS60KHZhalfT_SCS30KHZquarterT_SCS15KHZoneEighthT;
          if (seq != NULL && i_s < seq->list.count)
            start_mo = *seq->list.array[i_s];
          break;
        }
        default:
          break;
      }
    }
    int end_mo = start_mo + S * X - 1;

    /* TS 38.304 §7.1: PDCCH monitoring occasions for paging in the PF are sequentially numbered from zero
     * starting from the first such occasion. TS 38.213: MOs at offset + k*period; k0 = first in PF, k = current. */
    int diff = frame_start_slot - offset;
    int k0 = (diff <= 0) ? 0 : (diff + period - 1) / period;
    int k = (global_slot - offset) / period;
    int mo_index_in_pf = k - k0;

    return mo_index_in_pf >= start_mo && mo_index_in_pf <= end_mo;
  }

  return false;
}
