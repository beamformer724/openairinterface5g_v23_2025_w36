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

#include "shared_pointer.h"
#include "common/utils/utils.h"

static void lock(shared_pointer_t *p)
{
  DevAssert(pthread_mutex_lock(&p->m) == 0);
}

static void unlock(shared_pointer_t *p)
{
  DevAssert(pthread_mutex_unlock(&p->m) == 0);
}

shared_pointer_t *new_shared_pointer(void *p, void (*free)(void *p))
{
  shared_pointer_t *s = malloc_or_fail(sizeof(*s));
  s->p = p;
  s->free = free;
  s->count = 1;
  pthread_mutex_init(&s->m, NULL);
  return s;
}

void unref_shared_pointer(shared_pointer_t *p)
{
  lock(p);
  AssertFatal(p->count, "unref_shared_pointer() called for a pointer with count == 0\n");
  p->count--;
  if (p->count) {
    unlock(p);
    return;
  }
  unlock(p);
  p->free(p->p);
  free(p);
}

void ref_shared_pointer(shared_pointer_t *p)
{
  lock(p);
  AssertFatal(p->count, "ref_shared_pointer() called for a pointer with count == 0\n");
  p->count++;
  unlock(p);
}
