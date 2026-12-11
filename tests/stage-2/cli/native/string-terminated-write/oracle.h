// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_TERMINATED_WRITE_ORACLE_H
#define WOVE_TERMINATED_WRITE_ORACLE_H
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
static const unsigned char *original;
static unsigned char before[7];
static uint32_t first, terminator;
// Record original storage and the byte multiset independently of its exclusive native call.
static inline void fry_prepare(const unsigned char *buffer, uint32_t length, uint32_t start, uint32_t end) {
 (void)length; original = buffer; first = start; terminator = end; memcpy(before, buffer, sizeof before);
}
// Check the actual returned pointer, unchanged guards/tail/NUL, and the complete shuffled byte multiset.
static inline bool fry_observe(char *result) {
 if ((const void *)result != original + first) { return false; }
 unsigned counts[256] = {0};
 // Only bytes strictly before the first terminator may be permuted.
 for (uint32_t index = 0; index < sizeof before; ++index) {
  // Prefix and suffix guards include the original terminator and all bytes after it.
  if (index < first || index >= terminator) {
   if (original[index] != before[index]) { return false; }
  } else { ++counts[before[index]]; }
 }
 // Consume exactly the original multiset without imposing a nondeterministic order.
 for (uint32_t index = first; index < terminator; ++index) {
  if (counts[original[index]] == 0) { return false; }
  --counts[original[index]];
 }
 return true;
}
#endif
