<!-- SPDX-License-Identifier: CC-BY-4.0 -->

# E1AP Procedures

[[_TOC_]]

## Introduction
The E1 interface is between the gNB-CU-CP (Central Unit - Control Plane) and gNB-CU-UP (Central Unit - User Plane) nodes. This interface is governed by the E1 Application Protocol (E1AP) outlined in the 3GPP release 16 specifications, specifically in the documents:

* 3GPP TS 38.463 - E1 Application Protocol (E1AP)
* 3GPP TS 38.460 - E1 general aspects and principles
* 3GPP TS 38.461 - E1 interface: layer 1 
* 3GPP TS 38.462 - E1 interface: signaling transport

The E1AP protocol consists of the following sets of functions:

* E1 Interface Management functions
* E1 Bearer Context Management functions
* TEID allocation function

### E1 Bearer Context Management function
This function handles the establishment, modification, and release of E1 bearer contexts.

* E1 Bearer Context Establishment: initiation of E1 bearer context is by gNB-CU-CP and acceptance or rejection is determined by gNB-CU-UP based on admission control criteria (e.g., resource availability).
* E1 Bearer Context Modification: can be initiated by either gNB-CU-CP or gNB-CU-UP, with the receiving node having the authority to accept or reject the modification.
* Release of Bearer Context: can be triggered either directly by gNB-CU-CP or following a request from gNB-CU-UP.
* QoS-Flow to DRB Mapping Configuration: responsible for setting up and modifying the QoS-flow to DRB mapping configuration. gNB-CU-CP decides the flow-to-DRB mapping, generates SDAP and PDCP configurations, and provides them to gNB-CU-UP.

## OAI implementation

For the E1AP design in OAI, please refer to the [E1 Design](./E1-design.md) document.

### E1 re-establishment

The purpose of this procedure is to follow-up the re-establishment of RRC connection over the E1 interface. For all activated DRBs a Bearer Context Modification from CU-CP to CU-UP is necessary, according to clause 9.2.2.4 of 3GPP TS 38.463. If any modification to the bearer context is required, the CU-CP informs the CU-UP with the relevant IEs (e.g. in case of PDCP re-establishment, PDCP Configuration IE clause 9.3.1.38), Current implementation in OAI:

```mermaid
sequenceDiagram
  participant e as UE
  participant d as DU
  participant c as CUCP
  participant u as CUUP

  Note over e,c: RRCReestablishment Procedure
  e->>d: RRCReestablishmentRequest
  Note over d: initial_ul_rrc_message_transfer_f1ap
  d->>+c: Initial UL RRC Message Transfer (CCCH, new C-RNTI)
  Note over c: rrc_gNB_process_initial_ul_rrc_message
  Note over c: rrc_handle_RRCReestablishmentRequests
  c-->>+d: DL RRC Message Transfer
  note right of d: fallback to RRC establishment
  d-->>-e: RRCSetup
  e-->>d: RRCSetupComplete
  Note over c: rrc_gNB_generate_RRCReestablishment
  Note over c: cuup_notify_reestablishment
  Note over c: e1apCUCP_send_BEARER_CONTEXT_MODIFICATION_REQUEST
  c->>u: BEARER CONTEXT MODIFICATION REQUEST
  Note over u: e1apCUUP_handle_BEARER_CONTEXT_MODIFICATION_REQUEST
  Note over u: e1_bearer_context_modif
  Note over u: nr_pdcp_reestablishment
  c->>-d: DL RRC Message Transfer (old gNB DU F1AP UE ID)
  d->>e: RRCReestablishment
  Note over d: Fetch UE Context with old gNB DU F1AP UE ID and update C-RNTI
  e->>d: RRCReestablishmentComplete
  u->>c: BEARER CONTEXT MODIFICATION RESPONSE
  Note over c: e1apCUCP_handle_BEARER_CONTEXT_MODIFICATION_RESPONSE
```

## PDU Session Release

```mermaid
sequenceDiagram
    participant AMF
    participant CUCP
    participant CUUP
    participant DU
    participant UE
    AMF->>CUCP: NG PDU SESSION RESOURCE RELEASE COMMAND
    Note over CUCP: ngap_gNB_handle_pdusession_release_command
    CUCP->>CUCP: rrc_gNB_process_NGAP_PDUSESSION_RELEASE_COMMAND
    Note over CUCP: set status PDU_SESSION_STATUS_TORELEASE
    CUCP->>CUUP: E1 Bearer Context Modification Request
    Note over CUUP: release_gtpu_tunnel (GTP tunnel, PDCP, SDAP)
    CUUP->>CUCP: E1 Bearer Context Modification Response
    Note over CUCP: rrc_send_f1_ue_context_modification_request
    CUCP->>DU: F1 UE Context Modification Request
    Note over DU: handle_ue_context_drbs_release (release in MAC/RLC)
    DU->>CUCP: F1 UE Context Modification Response
    Note over CUCP: rrc_CU_process_ue_context_modification_response
    Note over CUCP: replace existing CellGroupConfig
    Note over CUCP: rrc_gNB_generate_dedicatedRRCReconfiguration
    CUCP->>UE: RRCReconfiguration (DRB release list, NAS PDU)
    UE->>CUCP: RRCReconfigurationComplete
    Note over CUCP: handle_rrcReconfigurationComplete
    Note over CUCP: rrc_gNB_send_NGAP_PDUSESSION_RELEASE_RESPONSE
    CUCP->>AMF: NG PDU SESSION RESOURCE RELEASE RESPONSE
    Note over CUCP: rm_drbs_by_pdusession (from stored RRC list)
    Note over CUCP: rm_pduSession (from stored RRC list)
```

# PDU Session Modification
```mermaid
sequenceDiagram
    participant UE
    participant DU
    participant CUCP as CU-CP
    participant CUUP as CU-UP
    participant AMF

    AMF->>CUCP: PDUSessionResourceModifyRequest
    Note over CUCP: ngap_gNB_handle_pdusession_modify_request
    CUCP->>CUCP: decodePDUSessionResourceModify
    CUCP->>CUCP: NGAP_PDUSESSION_MODIFY_REQ
    CUCP->>CUCP: rrc_gNB_process_NGAP_PDUSESSION_MODIFY_REQ
    opt UE not found or AMF_UE_ID mismatch
        CUCP->>AMF: NGAP_PDUSESSION_MODIFY_RESP (Failed PDU Session)
        Note over CUCP: stop further processing
    end

    loop nb_pdusessions_tomodify
        CUCP->>CUCP: find_pduSession(UE->pduSessions)
        alt Session not found
            CUCP->>CUCP: fill pdusessions_failed
        else Session found
            CUCP->>CUCP: nr_rrc_update_pdusession
            CUCP->>CUCP: nr_rrc_update_qos
            Note over CUCP: Optionally populate UE->DRB_ReleaseList
        end
    end

    alt !all_failed
        Note over CUCP: Pre-RRC step: E1/F1 updates
        Note over CUCP: Build E1AP DRB-To-Remove/To-Modify/To-Setup lists<br/>(populated during nr_rrc_update_pdusession)
        CUCP->>CUUP: E1 BEARER CONTEXT MOD REQUEST (DRB-To-Remove/To-Modify/To-Setup)
        Note over CUUP: e1_bearer_context_modif()<br/>Process DRB modifications, removals, and setups<br/>Update PDCP/SDAP entities, GTP tunnels
        CUUP->>CUCP: E1 BEARER CONTEXT MOD RESPONSE
        Note over CUCP: rrc_gNB_process_e1_bearer_context_modif_resp<br/>Save F1-U tunnel info for new DRBs<br/>Mark PDU sessions with new DRBs as PDU_SESSION_STATUS_NEW
        Note over CUCP, DU: F1-U tunnel changes (new DRBs or DRB releases)
        CUCP->>DU: F1 UE Context Modification Request
        Note over DU: handle_ue_context_drbs_setup/release
        DU->>CUCP: F1 UE Context Modification Response
        Note over CUCP: rrc_CU_process_ue_context_modification_response
        CUCP->>CUCP: rrc_gNB_generate_dedicatedRRCReconfiguration

        Note over CUCP: <br/>Attach DRB_ToReleaseList (if any)<br/>Set transaction ID to RRC_PDUSESSION_MODIFY
        CUCP->>DU: rrc_deliver_dl_rrc_message
        DU->>UE: RRCReconfiguration (DCCH)
        UE->>DU: RRCReconfigurationComplete
        DU->>CUCP: F1AP_UL_RRC_MESSAGE
        Note over CUCP: rrc_gNB_decode_dcch
        Note over CUCP: handle_rrcReconfigurationComplete<br/>Calls rrc_gNB_send_NGAP_PDUSESSION_MODIFY_RESP<br/>(DRBs already removed earlier in nr_rrc_update_pdusession)

        CUCP->>CUCP: rrc_gNB_send_NGAP_PDUSESSION_MODIFY_RESP
        loop UE->pduSessions (matching transaction ID)
            alt ESTABLISHED
                Note over CUCP: Update status to ESTABLISHED<br/>Fill NGAP message (modified)<br/>Include QoS flow list
            else PDU_SESSION_STATUS_FAILED
                Note over CUCP: Fill NGAP message (failed to modify)<br/>Include cause
            end
        end
        CUCP->>AMF: NGAP_PDUSESSION_MODIFY_RESP
    else msg->nb_of_pdusessions_failed > 0
        Note over CUCP: PDU Session failed to modify
        CUCP->>AMF: NGAP_PDUSESSION_MODIFY_RESP
end
```

# QoS Flows Handling

## Overview

This section describes the end-to-end handling of QoS flows in the OAI 5G SA implementation. QoS flows are
the finest granularity of QoS differentiation in 5G systems. According to 3GPP specs, each PDU session can
contain multiple QoS flows (maximum 64). Each QoS flow is mapped to exactly one Data Radio Bearer (DRB)
within the gNB, but multiple QoS flows can be mapped to the same DRB. The mapping is determined by the
CU-CP and configured in the CU-UP via E1AP, and in the UE via RRC signaling. Each PDU session is mapped
to a SDAP entity and can contain multiple DRBs, each of which may carry multiple QoS flows.

**Key Standards:**
- **3GPP TS 23.501**: 5G System Architecture (6.2.5, Quality of service)
- **3GPP TS 37.324**: SDAP Protocol (QoS flow to DRB mapping, 5.3)
- **3GPP TS 38.463**: E1AP (Bearer Context Management with QoS flows)
- **3GPP TS 29.281**: GTP-U (QFI marking)
- **3GPP TS 38.331**: RRC (Radio Bearer Configuration)

**Trigger:** PDU Session Establishment or Modification from 5G Core (AMF/SMF)

The PDU session setup flow in OAI begins when the gNB receives an NGAP PDU Session Resource Setup Request
from the AMF, containing session parameters and QoS flow information. These flows are stored in the UE
context and passed to the RRC layer, which maps each QoS flow to a DRB and prepares the E1AP Bearer
Context Setup Request for the CU-UP. The CU-UP then creates the corresponding PDCP and SDAP bearers,
establishes F1-U and N3 GTP-U tunnels, and returns a Bearer Context Setup Response. The GTP-U layer stores
QFI-to-DRB mappings for tunnel management, while the SDAP layer maintains QFI-to-DRB tables for both
uplink and downlink packet routing.

During data transfer, uplink packets are demultiplexed using the QFI from the GTP-U header, and downlink
packets are marked with their QFI before being sent to the UPF, ensuring consistent QoS-based traffic
handling end-to-end.

## Sequence Diagram

```mermaid
sequenceDiagram
    autonumber
    participant UE
    participant DU
    participant CUCP as CU-CP
    participant CUUP as CU-UP
    participant CN5G

    CN5G->>CUCP: NGAP PDU Session Setup Request
    Note over CUCP: Contains QoS Flow List<br/>(QFI, 5QI, ARP, GFBR, MFBR)<br/>and N3 tunnel info
    Note over CUCP: ngap_gNB_handle_pdusession_setup_request()

    CUCP->>CUCP: Map QoS flows to DRBs
    Note over CUCP: nr_rrc_add_bearers()<br/>Intelligent QoS to DRB mapping<br/>Creates DRBs and assigns QFI->DRB<br/>Supports multiple QoS flows per DRB
    Note over CUCP: fill_e1_drb_to_setup()<br/>Called when building E1 request<br/>Iterates through QoS flows per DRB<br/>Populates E1AP DRB setup structure

    CUCP->>CUUP: E1AP Bearer Context Setup Request
    Note over CUCP,CUUP: Contains:<br/>- PDU sessions with DRBs<br/>- Each DRB has QoS flow list<br/>- SDAP config (default DRB, header)

    Note over CUUP: e1_bearer_context_setup()

    rect rgb(0, 41, 102)
        Note over CUUP: Process each DRB
        CUUP->>CUUP: fill_e1_qos_flows_setup()
        Note over CUUP: Extract QFI values from QoS flows<br/>Store in bearer structure

        CUUP->>CUUP: Create PDCP and SDAP entities
        Note over CUUP: e1_add_bearers()<br/>Calls nr_pdcp_add_drb()<br/>Calls nr_sdap_addmod_entity()<br/>Configure QFI to DRB mapping table
    end

    rect rgb(79, 0, 87)
        Note over CUUP: Validate QFI limits
        CUUP->>CUUP: Check total_qfis <= 64
        Note over CUUP: 3GPP compliance:<br/>Max 64 QoS flows per PDU session
    end

    CUUP->>CUUP: Create F1-U Tunnel (per DRB)
    Note over CUUP: newGtpuCreateTunnel()<br/>n_rbs=0 (no QFI marking in F1)

    CUUP->>CUUP: Create N3 Tunnel (per PDU session)
    Note over CUUP: newGtpuCreateTunnel()<br/>with QFI to bearer mapping<br/>stores bearers[] array

    CUUP->>CUCP: E1AP Bearer Context Setup Response
    Note over CUCP,CUUP: Contains:<br/>- F1-U tunnel info (per DRB)<br/>- N3 tunnel info (CUUP TEID)

    CUCP->>DU: F1AP UE Context Setup Request
    Note over CUCP,DU: Setup DRBs with QoS parameters
    Note over DU: handle_ue_context_drbs_setup()<br/>Extract QoS priority from flows<br/>Configure logical channels
    DU->>CUCP: F1AP UE Context Setup Response

    CUCP->>CUCP: Generate RRCReconfiguration
    Note over CUCP: Include:<br/>- DRB-ToAddModList<br/>- SDAP-Config (QFI mappings)
    CUCP->>DU: DL RRC Message Transfer
    DU->>UE: RRCReconfiguration (SRB)

    Note over UE: Configure DRBs and SDAP<br/>Update QFI to DRB mapping table
    UE->>DU: RRCReconfigurationComplete
    DU->>CUCP: UL RRC Message Transfer

    CUCP->>CN5G: NGAP PDU Session Resource Setup Response

    Note over CN5G,UE: ===== Data Plane Active =====

    rect rgb(0, 97, 0)
        Note over CN5G,CUUP: DOWNLINK Data Flow
        CN5G->>CUUP: GTP-U packet (N3) with QFI
        Note over CUUP: Extract QFI from GTP-U extension header<br/>(PDU Session Container)
        CUUP->>CUUP: Lookup DRB from QFI
        Note over CUUP: Search bearers[] array in tunnel context<br/>Match QFI → find rb_id<br/>Route to correct SDAP entity
        CUUP->>CUUP: SDAP processes packet
        Note over CUUP: Add/remove SDAP header<br/>based on config (has_sdap_dl)
        CUUP->>CUUP: PDCP processes packet
        CUUP->>DU: F1-U GTP tunnel (no QFI marking)
        DU->>UE: Radio bearer
    end

    rect rgb(0, 97, 81)
        Note over UE,CN5G: UPLINK Data Flow
        UE->>DU: Radio bearer
        DU->>CUUP: F1-U GTP tunnel (no QFI marking)
        CUUP->>CUUP: PDCP processes packet
        CUUP->>CUUP: SDAP extracts QFI from header
        Note over CUUP: Extract QFI from SDAP header<br/>(if has_sdap_ul = true)<br/>or use default QFI for DRB
        CUUP->>CUUP: Forward to GTP-U with QFI
        Note over CUUP: SDAP calls gtpv1uSendDirectWithQFI()
        CUUP->>CN5G: GTP-U with QFI marking
        Note over CUUP: Adds PDU Session Container<br/>extension header with<br/>UL PDU Session Information IE (QFI)
    end
```
