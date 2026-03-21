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

#include "f1ap_common.h"
#include "f1ap_du_paging.h"
#include "lib/f1ap_paging.h"
#include "conversions.h"
#include "oai_asn1.h"
#include "openair2/RRC/LTE/rrc_proto.h"
#include "common/utils/LOG/log.h"
#include "openair2/RRC/NR/MESSAGES/asn1_msg.h"
#include "openair2/LAYER2/nr_rlc/nr_rlc_oai_api.h"
#include "openair2/LAYER2/NR_MAC_gNB/mac_rrc_dl_handler.h"

/** @brief Handle F1AP Paging message at DU.
 *
 * Decodes the F1AP Paging PDU and, for CN UE identity (5G-S-TMSI), builds the
 * NR RRC Paging message (PCCH, TS 38.331 §8.2), then delivers it as an RLC SDU
 * to the dedicated PCCH entity via nr_rlc_pcch_recv_sdu(), together with the
 * UE_ID (ue_identity_index_value mod 1024) for PF/PO (TS 38.304 §7). RLC stores
 * the SDU and UE_ID; MAC will pull the PDU at paging occasion and schedule it.
 * RAN UE paging identity is not supported.
 *
 * @param instance  DU instance (used as module_id for RLC).
 * @param assoc_id  SCTP association (unused).
 * @param stream    Stream (unused).
 * @param pdu       F1AP Paging PDU to decode and process.
 * @return 0 on success, -1 on decode failure. */
int DU_handle_Paging(instance_t instance, sctp_assoc_t assoc_id, uint32_t stream, F1AP_F1AP_PDU_t *pdu)
{
  f1ap_paging_t decoded = {0};

  DevAssert(pdu);
  (void)assoc_id;
  (void)stream;

  if (LOG_DEBUGFLAG(DEBUG_ASN1)) {
    xer_fprint(stdout, &asn_DEF_F1AP_F1AP_PDU, pdu);
  }

  if (!decode_f1ap_paging(&decoded, pdu)) {
    LOG_E(F1AP, "Failed to decode F1AP Paging\n");
    return -1;
  }

  LOG_I(F1AP,
        "[DU %ld] Decoded F1AP Paging: ue_identity_index_value=%u, identity_type=%d, n_cells=%u\n",
        instance,
        decoded.ue_identity_index_value,
        decoded.identity_type,
        decoded.n_cells);

  /* Build PCCH from F1AP Paging and deliver as RLC SDU (TS 38.331 §8.2). */
  if (decoded.identity_type == F1AP_PAGING_IDENTITY_CN_UE) {
    const uint32_t tmsi = decoded.identity.cn_ue_paging_identity;
    const uint16_t ue_id = decoded.ue_identity_index_value % 1024;
    nr_mac_handle_paging_pcch(instance, tmsi, ue_id);
  } else {
    LOG_D(F1AP, "RAN UE paging identity not supported\n");
  }

  free_f1ap_paging(&decoded);
  return 0;
}
