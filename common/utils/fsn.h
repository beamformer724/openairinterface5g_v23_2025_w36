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

#ifndef FSN_H_
#define FSN_H_

#include <stdint.h>
#include <stdbool.h>

/// helper type to encapsulate a frame/slot combination in a single type.
/// Currently only used in the UL preprocessor. Note: if you use this type
/// further, please refactor it into a common type first.
typedef struct fsn {
  uint16_t f; /// frame
  uint16_t s; /// slot
  uint8_t mu; /// numerology
} fsn_t;

/* \brief Add delta slots to fsn. Note that this depends also on the stored
 * numerology inside fsn. */
fsn_t fsn_add_delta(fsn_t fsn, uint32_t delta);

/* \brief Get difference of slots for a and b.
 * \note asserts if numerology not the same. */
int fsn_get_diff(fsn_t a, fsn_t b);

/* \brief Gets the larger of two fsns */
fsn_t fsn_get_max(fsn_t a, fsn_t b);

/* \brief Compare if both fsn_t's are equal */
bool fsn_equal(fsn_t a, fsn_t b);

/* \brief Determine if told is in the past of tnew. The threshold is 512
 * frames. */
bool fsn_in_the_past(fsn_t told, fsn_t tnew);

#endif /* FSN_H_ */
