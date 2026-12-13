// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_COUNTED_WIDE_ORACLE_H
#define WOVE_COUNTED_WIDE_ORACLE_H
#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <wchar.h>
static const wchar_t *counted_left;
static const wchar_t *counted_right;
static size_t counted_left_width;
static size_t counted_right_width;
static wchar_t counted_left_copy[8];
static wchar_t counted_right_copy[8];
// Capture original addresses and complete fixture inputs, without imposing the later native comparison count.
static inline bool counted_prepare(const wchar_t *left, size_t left_width,
 const wchar_t *right, size_t right_width) {
 // Only the fixture snapshot capacities are bounded here; inputs obey their native readability obligations.
 if (left == NULL || right == NULL || left_width > 8 || right_width > 8) {
  return false;
 }
 counted_left = left;
 counted_right = right;
 counted_left_width = left_width;
 counted_right_width = right_width;
 wmemcpy(counted_left_copy, left, left_width);
 wmemcpy(counted_right_copy, right, right_width);
 return true;
}
// Check original pointer identity, full native signed result/errno and every original source element.
static inline bool counted_observe(const wchar_t *left, const wchar_t *right,
 size_t count, int result, int actual_errno) {
 const int saved_errno = errno;
 errno = EDOM;
#ifdef WOVE_TEST_CASECMP
 const int expected = wcsncasecmp(counted_left_copy, counted_right_copy, count);
#else
 const int expected = wcsncmp(counted_left_copy, counted_right_copy, count);
#endif
 const int expected_errno = errno;
 errno = saved_errno;
 return left == counted_left && right == counted_right && result == expected &&
  actual_errno == expected_errno &&
  wmemcmp(left, counted_left_copy, counted_left_width) == 0 &&
  wmemcmp(right, counted_right_copy, counted_right_width) == 0;
}
// Preserve the actual target-native maximum count without assuming size_t's width.
static inline size_t counted_max(void) { return SIZE_MAX; }
#endif
