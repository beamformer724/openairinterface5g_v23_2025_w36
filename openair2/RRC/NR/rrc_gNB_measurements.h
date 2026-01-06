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

#ifndef RRC_GNB_MEASUREMENTS_H_
#define RRC_GNB_MEASUREMENTS_H_

/* void *ue is actually gNB_RRC_UE_t *ue but this cannot be used because
 * including "openair2/RRC/NR/nr_rrc_defs.h" breaks the compilation of
 * nr-uesoftmodem
 * to be fixed if it's seen as a problem
 */

int allocate_measurement_object_id(void *ue);
void free_measurement_object_id(void *ue, int mo_id);

int allocate_measurement_id(void *ue);
void free_measurement_id(void *ue, int mo_id);

int allocate_report_config_id(void *ue);
void free_report_config_id(void *ue, int mo_id);

#endif /* RRC_GNB_MEASUREMENTS_H_ */
