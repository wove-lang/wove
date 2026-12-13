// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_UCHAR_DECODE_ORACLE_H
#define WOVE_UCHAR_DECODE_ORACLE_H
#include "conversion-oracle.h"
// Continue independent valid state copies without reading opaque state representation.
static inline bool fixture_decode16_state(const mbstate_t *actual, const mbstate_t *reference) {
 if (actual == NULL) return true;
 if ((mbsinit(actual) != 0) != (mbsinit(reference) != 0)) return false;
 const char samples[][4] = {{'A', 0, 0, 0}, {(char)0xe2, (char)0x82, (char)0xac, 0}, {(char)0xf0, (char)0x9f, (char)0x98, (char)0x80}, {0, 0, 0, 0}};
 const size_t widths[] = {1, 3, 4, 0};
 const int saved_errno = errno;
 bool equal = true;
 // Every continuation starts with new actual/reference copies; unspecified error states are discarded.
 for (size_t i = 0; i < sizeof widths / sizeof widths[0]; ++i) {
  mbstate_t a = *actual, b = *reference;
  char16_t left = 85, right = 85;
  errno = EDOM;
  const size_t ra = mbrtoc16(&left, samples[i], widths[i], &a);
  const int ea = errno;
  errno = EDOM;
  const size_t rb = mbrtoc16(&right, samples[i], widths[i], &b);
  const int eb = errno;
  if (ra != rb || ea != eb || left != right) equal = false;
  if (ra != SIZE_MAX && (mbsinit(&a) != 0) != (mbsinit(&b) != 0)) equal = false;
 }
 errno = saved_errno;
 return equal;
}
// Replay the original pointer/count/output operands with an independent explicit state and original guards.
static inline bool fixture_decode16(const char *input, size_t count, bool absent_output,
 const char16_t *actual, size_t visible, const mbstate_t *state, mbstate_t *reference, size_t result, int error) {
 if (visible != 3) return false;
 char16_t expected[] = {85, 85, 85};
 const int saved_errno = errno;
 errno = EDOM;
 const size_t converted = mbrtoc16(absent_output ? NULL : expected + 1, input, count, reference);
 const int conversion_errno = errno;
 bool equal = result == converted && error == conversion_errno;
 // A complete valid unit writes only the original middle element; all no-store outcomes preserve its marker.
 for (size_t i = 0; i < visible; ++i) {
  if (actual[i] != expected[i]) equal = false;
 }
 if (converted != SIZE_MAX && !fixture_decode16_state(state, reference)) equal = false;
 errno = saved_errno;
 return equal;
}
// Continue independent valid state copies without reading opaque state representation.
static inline bool fixture_decode32_state(const mbstate_t *actual, const mbstate_t *reference) {
 if (actual == NULL) return true;
 if ((mbsinit(actual) != 0) != (mbsinit(reference) != 0)) return false;
 const char samples[][4] = {{'A', 0, 0, 0}, {(char)0xe2, (char)0x82, (char)0xac, 0}, {(char)0xf0, (char)0x9f, (char)0x98, (char)0x80}, {0, 0, 0, 0}};
 const size_t widths[] = {1, 3, 4, 0};
 const int saved_errno = errno;
 bool equal = true;
 // Every continuation starts with new actual/reference copies; unspecified error states are discarded.
 for (size_t i = 0; i < sizeof widths / sizeof widths[0]; ++i) {
  mbstate_t a = *actual, b = *reference;
  char32_t left = 85, right = 85;
  errno = EDOM;
  const size_t ra = mbrtoc32(&left, samples[i], widths[i], &a);
  const int ea = errno;
  errno = EDOM;
  const size_t rb = mbrtoc32(&right, samples[i], widths[i], &b);
  const int eb = errno;
  if (ra != rb || ea != eb || left != right) equal = false;
  if (ra != SIZE_MAX && (mbsinit(&a) != 0) != (mbsinit(&b) != 0)) equal = false;
 }
 errno = saved_errno;
 return equal;
}
// Replay the original pointer/count/output operands with an independent explicit state and original guards.
static inline bool fixture_decode32(const char *input, size_t count, bool absent_output,
 const char32_t *actual, size_t visible, const mbstate_t *state, mbstate_t *reference, size_t result, int error) {
 if (visible != 3) return false;
 char32_t expected[] = {85, 85, 85};
 const int saved_errno = errno;
 errno = EDOM;
 const size_t converted = mbrtoc32(absent_output ? NULL : expected + 1, input, count, reference);
 const int conversion_errno = errno;
 bool equal = result == converted && error == conversion_errno;
 // A complete valid unit writes only the original middle element; all no-store outcomes preserve its marker.
 for (size_t i = 0; i < visible; ++i) {
  if (actual[i] != expected[i]) equal = false;
 }
 if (converted != SIZE_MAX && !fixture_decode32_state(state, reference)) equal = false;
 errno = saved_errno;
 return equal;
}
#endif
