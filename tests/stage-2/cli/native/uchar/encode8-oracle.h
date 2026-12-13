// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_UCHAR_ENCODE8_ORACLE_H
#define WOVE_UCHAR_ENCODE8_ORACLE_H
#include "conversion-oracle.h"
// Compare semantic encoder continuations, including incomplete UTF-8 prefixes.
static inline bool fixture_encode8_state(const mbstate_t *actual, const mbstate_t *reference) {
 if (actual == NULL) return true;
 if ((mbsinit(actual) != 0) != (mbsinit(reference) != 0)) return false;
 const char8_t samples[] = {0,65,0x80,0xc2,0xf0,0x9f,0x98,0x82,0xac};
 const int saved_errno = errno;
 bool equal = true;
 // Invalid sample continuations are compared as errors and then discarded.
 for (size_t i = 0; i < sizeof samples / sizeof samples[0]; ++i) {
  mbstate_t a = *actual, b = *reference;
  char left[MB_LEN_MAX], right[MB_LEN_MAX];
  memset(left,85,sizeof left);
  memset(right,85,sizeof right);
  errno = EDOM;
  const size_t ra = c8rtomb(left,samples[i],&a);
  const int ea = errno;
  errno = EDOM;
  const size_t rb = c8rtomb(right,samples[i],&b);
  const int eb = errno;
  if (ra != rb || ea != eb) equal = false;
  // Error-state/output contents remain unspecified.
  if (ra != SIZE_MAX) {
   if (memcmp(left,right,sizeof left) != 0 || (mbsinit(&a) != 0) != (mbsinit(&b) != 0)) equal = false;
  }
 }
 errno = saved_errno;
 return equal;
}
// Replay the original code unit, nullable output and current live output bound.
static inline bool fixture_encode8(char8_t character, const char *actual, size_t visible,
 size_t capacity, bool absent_output, const mbstate_t *state, mbstate_t *reference, size_t result, int error) {
 if (capacity != (size_t)MB_CUR_MAX || capacity > MB_LEN_MAX || visible != capacity + 3) return false;
 char expected[MB_LEN_MAX+3];
 memset(expected,85,sizeof expected);
 const int saved_errno = errno;
 errno = EDOM;
 const size_t converted = c8rtomb(absent_output ? NULL : expected+1,character,reference);
 const int conversion_errno = errno;
 bool equal = result == converted && error == conversion_errno;
 // Failed in-prefix bytes are unspecified, while guards and absent output remain untouched.
 for (size_t i = 0; i < visible; ++i) {
  const bool guarded = absent_output || i == 0 || i >= 1+capacity;
  if (guarded && actual[i] != 85) equal = false;
  if (converted != SIZE_MAX && actual[i] != expected[i]) equal = false;
 }
 if (converted != SIZE_MAX && !fixture_encode8_state(state,reference)) equal = false;
 errno = saved_errno;
 return equal;
}
#endif
