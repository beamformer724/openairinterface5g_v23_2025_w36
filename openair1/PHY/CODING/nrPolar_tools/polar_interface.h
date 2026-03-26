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

/*! \file openair1/PHY/CODING/nrPolar_tools/polar_interface.h
 * \brief interface for libraries implementing coding/decoding algorithms
 * \author Abdennour ABDI
 * \date Mar. 2026
 * \company NorAntenna
 * \email: abdennour.nro@gmail.com
 */
#ifndef __POLAR_INTERFACE__H__
#define __POLAR_INTERFACE__H__

#include <stdint.h>
#include "PHY/CODING/nrPolar_tools/nr_polar_defs.h"


typedef int32_t(polar_init_t)(void);
typedef int32_t(polar_shutdown_t)(void);

typedef void(polar_enc_t)(uint64_t *in, void *out, polar_type_t type, uint16_t len, uint8_t aggregation_level, uint32_t crcmask);

typedef uint32_t(polar_dec_t)(int16_t *in, uint64_t *out, polar_type_t type, uint16_t len, uint8_t aggregation_level);

typedef struct polar_interface_s {
  polar_init_t *polar_init;
  polar_shutdown_t *polar_shutdown;
  polar_dec_t *polar_decoder;
  polar_enc_t *polar_encoder;
} polar_interface_t;

// Functions to load and free the Polar library
int load_polar_interface(const char *version, polar_interface_t *itf);
int free_polar_interface(polar_interface_t *itf);

polar_dec_t polar_decoder;
polar_enc_t polar_encoder;

#endif
