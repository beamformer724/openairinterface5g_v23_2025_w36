/*
 * SPDX-License-Identifier: LicenseRef-CSSL-1.0
 */

#ifndef BITS_H_
#define BITS_H_

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "assertions.h"

uint64_t reverse_bits(uint64_t in, int n_bits);
void reverse_bits_u8(uint8_t const* in, size_t sz, uint8_t* out);

static inline int get_first_bit_index(const uint8_t *arr, int sz)
{
  int i = 0;
  // Bulk processing (4 bytes at a time)
  // We stop when there's less than a full 'uint' left
  for (; i <= sz - (int)sizeof(uint); i += sizeof(uint)) {
    uint temp;
    memcpy(&temp, arr + i, sizeof(uint));
    if (temp != 0)
      return (i * 8) + __builtin_ctz(temp);
  }
  // Tail processing (byte by byte)
  for (; i < sz; i++) {
    if (arr[i] != 0)
      return (i * 8) + __builtin_ctz(arr[i]);
  }
  return -1;
}

static inline int get_last_bit_index(const uint8_t *arr, int sz)
{
  if (sz <= 0)
    return -1;
  int i = sz - 1;
  // Calculate how many full 4-byte we have
  int num = sz / (int)sizeof(uint32_t);
  int limit = num * (int)sizeof(uint32_t);
  // Handle the trailing bytes (0 to 3 bytes) searching backward
  for (; i >= limit; i--) {
    if (arr[i] != 0)
      return (i * 8) + (7 - __builtin_clz((unsigned int)arr[i] << 24));
  }
  // Bulk processing searching backward
  // We iterate through sections by calculating their byte offset
  for (int j = num - 1; j >= 0; j--) {
    uint32_t temp;
    int byte_offset = j * (int)sizeof(uint32_t);
    // Use the base pointer 'arr' + offset to avoid the pointer cast
    memcpy(&temp, arr + byte_offset, sizeof(uint32_t));
    if (temp != 0)
      return (byte_offset * 8) + (31 - __builtin_clz(temp));
  }
  return -1;
}

static inline int count_bits(const uint8_t *arr, int sz)
{
  int ret = 0;
  size_t i = 0;
  size_t len = (size_t)sz;
  // Fast path: 8 bytes at a time
  while (i + sizeof(uint64_t) <= len) {
    uint64_t temp;
    memcpy(&temp, &arr[i], sizeof(uint64_t));
    ret += __builtin_popcountll(temp);
    i += sizeof(uint64_t);
  }
  // Fallback path: 1 byte at a time
  while (i < len) {
    ret += __builtin_popcount(arr[i]);
    i++;
  }
  return ret;
}

static __attribute__((always_inline)) inline int count_bits64(uint64_t v)
{
  return __builtin_popcountll(v);
}

static __attribute__((always_inline)) inline int count_bits64_with_mask(uint64_t v, int start, int num)
{
  uint64_t mask = ((1LL << num) - 1) << start;
  return count_bits64(v & mask);
}
#endif /* BITS_H_ */
