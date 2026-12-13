// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_NRT_ORACLE_H
#define WOVE_NRT_ORACLE_H
#include "restartable-oracle.h"
#define FIXTURE_NRT_CAPACITY 4u
#define FIXTURE_NRT_VISIBLE 6u
static const char *nrt_byte_base, *nrt_byte_next;
static const wchar_t *nrt_wide_base, *nrt_wide_next;
static size_t nrt_byte_width, nrt_wide_width;
static char nrt_byte_copy[8];
static wchar_t nrt_wide_copy[8];
// Capture the original byte address and complete source, independent of the later native input limit.
static inline bool fixture_nrt_bytes(const char *cursor, const char *input, size_t width) {
 // Fixture snapshots are bounded without imposing any relation between source width and native limit.
 if (cursor != input || width > sizeof nrt_byte_copy) return false;
 nrt_byte_base = input;
 nrt_byte_next = input;
 nrt_byte_width = width;
 memcpy(nrt_byte_copy, input, width);
 return true;
}
// Capture the original canonical wide-element address, preserving its actual native stride.
static inline bool fixture_nrt_wide(const wchar_t *cursor, const wchar_t *input, size_t width) {
 // The native oracle owns only its small fixture snapshot capacity.
 if (cursor != input || width > sizeof nrt_wide_copy / sizeof nrt_wide_copy[0]) return false;
 nrt_wide_base = input;
 nrt_wide_next = input;
 nrt_wide_width = width;
 wmemcpy(nrt_wide_copy, input, width);
 return true;
}
// Compare semantic continuation from copied valid states, including query-created partial state, without inspecting padding.
static inline bool fixture_nrt_state(const mbstate_t *actual, const mbstate_t *reference) {
 // Anonymous native state is intentionally opaque; its subsequent actual calls provide the continuation check.
 if (actual == NULL) return true;
 if ((mbsinit(actual) != 0) != (mbsinit(reference) != 0)) return false;
 const char samples[][3] = {{(char)0xac, 0, 0}, {(char)0x82, (char)0xac, 0}, {'A', 0, 0}, {0, 0, 0}};
 const size_t widths[] = {1, 2, 1, 1};
 const int saved_errno = errno;
 bool equal = true;
 // Every probe starts from fresh state copies; unspecified error states never affect a later observation.
 for (size_t i = 0; i < sizeof widths / sizeof widths[0]; ++i) {
  mbstate_t a = *actual, b = *reference;
  wchar_t left = 0, right = 0;
  errno = EDOM;
  const size_t ra = mbrtowc(&left, samples[i], widths[i], &a);
  const int ea = errno;
  errno = EDOM;
  const size_t rb = mbrtowc(&right, samples[i], widths[i], &b);
  const int eb = errno;
  if (ra != rb || ea != eb) equal = false;
  // Incomplete/error output is unspecified; compare only complete native characters and valid resulting states.
  if (ra != SIZE_MAX && ra != SIZE_MAX - 1 && left != right) equal = false;
  if (ra != SIZE_MAX && (mbsinit(&a) != 0) != (mbsinit(&b) != 0)) equal = false;
 }
 errno = saved_errno;
 return equal;
}
// Replay the original five-operand mbsnrtowcs call with an independent explicit state and target-native stopping behavior.
static inline bool fixture_nrt_mbs(const char *before, const char *after, const wchar_t *actual,
 size_t visible, size_t input_limit, size_t capacity, bool query, const mbstate_t *state,
 mbstate_t *reference, size_t result, int saved_errno) {
 // Native input readability belongs to the caller; only output/snapshot storage is bounded by the oracle.
 if (visible != FIXTURE_NRT_VISIBLE || (!query && capacity > FIXTURE_NRT_CAPACITY) || before != nrt_byte_next) return false;
 wchar_t expected[FIXTURE_NRT_VISIBLE];
 // Full initialized output and guards make every specified native write and no-write observable.
 for (size_t i = 0; i < visible; ++i) expected[i] = 85;
 const char *cursor = before;
 errno = EDOM;
 const size_t converted = mbsnrtowcs(query ? NULL : expected + 1, &cursor, input_limit, capacity, reference);
 const int conversion_errno = errno;
 nrt_byte_next = cursor;
 if (result != converted || saved_errno != conversion_errno || after != cursor) return false;
 if (memcmp(nrt_byte_base, nrt_byte_copy, nrt_byte_width) != 0) return false;
 // Encoding errors leave state and in-prefix output unspecified; original source and all outside guards remain checked.
 if (converted != SIZE_MAX && !fixture_nrt_state(state, reference)) return false;
 for (size_t i = 0; i < visible; ++i) {
  const bool guarded = query || i == 0 || i >= 1 + capacity;
  if (guarded && actual[i] != 85) return false;
  if (converted != SIZE_MAX && actual[i] != expected[i]) return false;
 }
 return true;
}
// Select the next explicit caller input limit from the independently verified native cursor, with no Wove pointer recovery.
static inline size_t fixture_nrt_mbs_remaining(void) {
 if (nrt_byte_next == NULL) return 0;
 return (size_t)(nrt_byte_base + nrt_byte_width - nrt_byte_next);
}
// Replay the original five-operand wcsnrtombs call with an independent explicit state and target-native stopping behavior.
static inline bool fixture_nrt_wcs(const wchar_t *before, const wchar_t *after, const char *actual,
 size_t visible, size_t input_limit, size_t capacity, bool query, const mbstate_t *state,
 mbstate_t *reference, size_t result, int saved_errno) {
 // Native input readability belongs to the caller; only output/snapshot storage is bounded by the oracle.
 if (visible != FIXTURE_NRT_VISIBLE || (!query && capacity > FIXTURE_NRT_CAPACITY) || before != nrt_wide_next) return false;
 char expected[FIXTURE_NRT_VISIBLE];
 // Full initialized output and guards make every specified native write and no-write observable.
 for (size_t i = 0; i < visible; ++i) expected[i] = 85;
 const wchar_t *cursor = before;
 errno = EDOM;
 const size_t converted = wcsnrtombs(query ? NULL : expected + 1, &cursor, input_limit, capacity, reference);
 const int conversion_errno = errno;
 nrt_wide_next = cursor;
 if (result != converted || saved_errno != conversion_errno || after != cursor) return false;
 if (wmemcmp(nrt_wide_base, nrt_wide_copy, nrt_wide_width) != 0) return false;
 // Encoding errors leave state and in-prefix output unspecified; original source and all outside guards remain checked.
 if (converted != SIZE_MAX && !fixture_nrt_state(state, reference)) return false;
 for (size_t i = 0; i < visible; ++i) {
  const bool guarded = query || i == 0 || i >= 1 + capacity;
  if (guarded && actual[i] != 85) return false;
  if (converted != SIZE_MAX && actual[i] != expected[i]) return false;
 }
 return true;
}
// Select the next explicit caller input limit from the independently verified native cursor, with no Wove pointer recovery.
static inline size_t fixture_nrt_wcs_remaining(void) {
 if (nrt_wide_next == NULL) return 0;
 return (size_t)(nrt_wide_base + nrt_wide_width - nrt_wide_next);
}
// Obtain a native invalid candidate without narrowing or relying on a Wove scalar width.
static inline wchar_t fixture_nrt_invalid(void) { return (wchar_t)-1; }
#endif
