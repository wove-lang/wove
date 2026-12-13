// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include "oracle.h"
#include <errno.h>

#ifdef FIXTURE_WIDE_COMPARE
// Compare the raw native signed result and errno, without assuming its magnitude.
bool compare_observe(const wchar_t *left, const wchar_t *right, int result, int error) {
 errno = EDOM;
 int expected = wcscasecmp(left, right);
 return result == expected && error == errno;
}

#endif

// Replay the original call into independent guarded native storage under the same locale.
bool format_observe(const wchar_t *actual, size_t width, size_t capacity,
 const wchar_t *format, const struct tm *calendar, size_t result, int error) {
 wchar_t expected[16];
 if (width != 16 || capacity > 14) return false;
 // Every guard and writable element starts with the same fixture-owned sentinel.
 for (size_t i = 0; i < width; ++i) expected[i] = 85;
 errno = EDOM;
 size_t wanted = wcsftime(expected + 1, capacity, format, calendar);
 if (result != wanted || error != errno) return false;
 // Failed or empty output is unspecified; compare only guards outside its writable prefix.
 for (size_t i = 0; i < width; ++i) {
  if ((wanted != 0 || i == 0 || i >= capacity + 1) && actual[i] != expected[i]) return false;
 }
 return true;
}
