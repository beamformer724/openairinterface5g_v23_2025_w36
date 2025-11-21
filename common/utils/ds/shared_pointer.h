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

#ifndef COMMON_UTILS_DS_SHARED_POINTER_H
#define COMMON_UTILS_DS_SHARED_POINTER_H

#include <pthread.h>

typedef struct {
  void *p;
  void (*free)(void *p);
  int count;
  pthread_mutex_t m;
} shared_pointer_t;

shared_pointer_t *new_shared_pointer(void *p, void (*free)(void *p));
void unref_shared_pointer(shared_pointer_t *p);
void ref_shared_pointer(shared_pointer_t *p);

#endif /* COMMON_UTILS_DS_SHARED_POINTER_H */
