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

#include <stdint.h>
#include "tree.h"
#include "ds/byte_array.h"
#include "common/platform_types.h"

#ifndef POS_ACT_UE_CONTEXT_H_
#define POS_ACT_UE_CONTEXT_H_

typedef struct positioning_activation_info_s {
  /* Tree related data */
  RB_ENTRY(positioning_activation_info_s) entries;
  rnti_t rnti;
} positioning_activation_info_t;

void pos_act_store_ue_context(const rnti_t rnti);
positioning_activation_info_t *pos_act_get_ue_context(rnti_t rnti);
positioning_activation_info_t *pos_act_detach_ue_context(rnti_t rnti);
void pos_act_free_ue_context(positioning_activation_info_t *ue_info);

#endif /* POS_ACT_UE_CONTEXT_H_ */
