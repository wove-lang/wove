/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_EXPLICIT_BZERO_ORACLE_H
#define WOVE_EXPLICIT_BZERO_ORACLE_H
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#if defined(__linux__)
enum { erase_storage = 15, erase_capacity = erase_storage - 2 };
static const unsigned char erase_initial[erase_storage] = {
 0xa5, 0x01, 0x80, 0xff, 0x00, 0x21, 0x42, 0x63,
 0x84, 0xa5, 0xc6, 0xe7, 0x08, 0x29, 0x5a
};

/* Give both independent buffers known binary contents and distinct outside guards. */
static inline void erase_fill(unsigned char *output, size_t storage) {
 /* The fixture passes exactly its owned allocation, never a synthetic native extent. */
 for (size_t index = 0; index < storage && index < erase_storage; ++index) {
  output[index] = erase_initial[index];
 }
}

/* Compare every byte and errno with a separate real native erase, including the untouched view tail. */
static inline bool erase_matches(const unsigned char *output, size_t storage,
                                 size_t count, int observed_errno) {
 unsigned char expected[erase_storage];
 /* A full-capacity view is passed even when count is zero or only a prefix is requested. */
 if (storage != erase_storage || count > erase_capacity) {
  return false;
 }
 erase_fill(expected, sizeof expected);
 errno = EDOM;
 explicit_bzero(expected + 1, count);
 const int expected_errno = errno;
 /* Preserve native errno rather than inventing a Wove success code for a void function. */
 if (observed_errno != expected_errno) {
  return false;
 }
 /* Check the contract independently as well as native equality, so two wrong counts cannot agree. */
 for (size_t index = 0; index < storage; ++index) {
  const unsigned char wanted = index > 0 && index <= count ? 0 : erase_initial[index];
  /* The prefix guard, erased bytes, unrequested tail and suffix guard all remain observable. */
  if (output[index] != expected[index] || output[index] != wanted) {
   return false;
  }
 }
 return true;
}

/* Retain the native size_t high bit for rejection before any native call. */
static inline size_t erase_high_count(void) {
 return SIZE_MAX / 2 + 1;
}
#endif
#endif
