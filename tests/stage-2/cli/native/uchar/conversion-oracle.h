// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_UCHAR_CONVERSION_ORACLE_H
#define WOVE_UCHAR_CONVERSION_ORACLE_H
#include <uchar.h>
#include <limits.h>
#include "multibyte-oracle.h"
// Form an original native byte without assuming the signed width of char.
static inline char fixture_byte(unsigned value) { return (char)(unsigned char)value; }
// Copy reference state in C independently of the Wove value-copy operation under test.
static inline mbstate_t fixture_copy_state(const mbstate_t *input) { return *input; }
// Continue copied valid states with the same original native encoder, including pending-unit state.
static inline bool fixture_encode16_state(const mbstate_t *actual, const mbstate_t *reference) {
 if (actual == NULL) return true;
 if ((mbsinit(actual) != 0) != (mbsinit(reference) != 0)) return false;
 const char16_t samples[] = {0, 65, 0xde00, 0xd83d, 0x20ac};
 const int saved_errno = errno;
 bool equal = true;
 // Every actual/reference pair has fresh state copies and independent initialized output.
 for (size_t i = 0; i < sizeof samples / sizeof samples[0]; ++i) {
  mbstate_t a = *actual, b = *reference;
  char left[MB_LEN_MAX], right[MB_LEN_MAX];
  memset(left, 85, sizeof left);
  memset(right, 85, sizeof right);
  errno = EDOM;
  const size_t ra = c16rtomb(left, samples[i], &a);
  const int ea = errno;
  errno = EDOM;
  const size_t rb = c16rtomb(right, samples[i], &b);
  const int eb = errno;
  if (ra != rb || ea != eb) equal = false;
  // Error-state/output contents are unspecified and are never reused or compared.
  if (ra != SIZE_MAX) {
   if (memcmp(left, right, sizeof left) != 0 || (mbsinit(&a) != 0) != (mbsinit(&b) != 0)) equal = false;
  }
 }
 errno = saved_errno;
 return equal;
}
// Replay the original encoder with its full native unit, nullable output and current live bound.
static inline bool fixture_encode16(char16_t character, const char *actual, size_t visible,
 size_t capacity, bool absent_output, const mbstate_t *state, mbstate_t *reference, size_t result, int error) {
 if (capacity != (size_t)MB_CUR_MAX || capacity > MB_LEN_MAX || visible != capacity + 3) return false;
 char expected[MB_LEN_MAX + 3];
 memset(expected, 85, sizeof expected);
 const int saved_errno = errno;
 errno = EDOM;
 const size_t converted = c16rtomb(absent_output ? NULL : expected + 1, character, reference);
 const int conversion_errno = errno;
 bool equal = result == converted && error == conversion_errno;
 // Inspect specified native bytes, original guards and all query storage; failed in-prefix bytes stay unspecified.
 for (size_t i = 0; i < visible; ++i) {
  const bool guarded = absent_output || i == 0 || i >= 1 + capacity;
  if (guarded && actual[i] != 85) equal = false;
  if (converted != SIZE_MAX && actual[i] != expected[i]) equal = false;
 }
 if (converted != SIZE_MAX && !fixture_encode16_state(state, reference)) equal = false;
 errno = saved_errno;
 return equal;
}
// Continue copied valid states with the same original native encoder, including pending-unit state.
static inline bool fixture_encode32_state(const mbstate_t *actual, const mbstate_t *reference) {
 if (actual == NULL) return true;
 if ((mbsinit(actual) != 0) != (mbsinit(reference) != 0)) return false;
 const char32_t samples[] = {0, 65, 0xde00, 0xd83d, 0x20ac};
 const int saved_errno = errno;
 bool equal = true;
 // Every actual/reference pair has fresh state copies and independent initialized output.
 for (size_t i = 0; i < sizeof samples / sizeof samples[0]; ++i) {
  mbstate_t a = *actual, b = *reference;
  char left[MB_LEN_MAX], right[MB_LEN_MAX];
  memset(left, 85, sizeof left);
  memset(right, 85, sizeof right);
  errno = EDOM;
  const size_t ra = c32rtomb(left, samples[i], &a);
  const int ea = errno;
  errno = EDOM;
  const size_t rb = c32rtomb(right, samples[i], &b);
  const int eb = errno;
  if (ra != rb || ea != eb) equal = false;
  // Error-state/output contents are unspecified and are never reused or compared.
  if (ra != SIZE_MAX) {
   if (memcmp(left, right, sizeof left) != 0 || (mbsinit(&a) != 0) != (mbsinit(&b) != 0)) equal = false;
  }
 }
 errno = saved_errno;
 return equal;
}
// Replay the original encoder with its full native unit, nullable output and current live bound.
static inline bool fixture_encode32(char32_t character, const char *actual, size_t visible,
 size_t capacity, bool absent_output, const mbstate_t *state, mbstate_t *reference, size_t result, int error) {
 if (capacity != (size_t)MB_CUR_MAX || capacity > MB_LEN_MAX || visible != capacity + 3) return false;
 char expected[MB_LEN_MAX + 3];
 memset(expected, 85, sizeof expected);
 const int saved_errno = errno;
 errno = EDOM;
 const size_t converted = c32rtomb(absent_output ? NULL : expected + 1, character, reference);
 const int conversion_errno = errno;
 bool equal = result == converted && error == conversion_errno;
 // Inspect specified native bytes, original guards and all query storage; failed in-prefix bytes stay unspecified.
 for (size_t i = 0; i < visible; ++i) {
  const bool guarded = absent_output || i == 0 || i >= 1 + capacity;
  if (guarded && actual[i] != 85) equal = false;
  if (converted != SIZE_MAX && actual[i] != expected[i]) equal = false;
 }
 if (converted != SIZE_MAX && !fixture_encode32_state(state, reference)) equal = false;
 errno = saved_errno;
 return equal;
}
#endif
