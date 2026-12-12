// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include "oracle.h"
#include <errno.h>
#include <stdint.h>

static const wchar_t *original;
static size_t original_length;
static size_t original_start;
static wchar_t expected[8];
static const wchar_t *expected_pointer;
static int expected_errno;

// Compute the independent native operation before acquiring the exclusive destination loan.
bool wide_prepare(const wchar_t *destination, size_t length, size_t start,
 const wchar_t *source, size_t width, size_t count, int32_t operation,
 wchar_t character) {
 // Keep all reference operations inside the fixture's original element capacities.
 if (length > sizeof expected / sizeof expected[0] || start > length ||
     count > length - start || (operation < 2 && count > width)) {
  return false;
 }
 original = destination;
 original_length = length;
 original_start = start;
 wmemcpy(expected, destination, length);
 errno = EDOM;
 wchar_t *returned;
 // Exercise each complete native signature without replacing any operand.
 if (operation == 0) {
  returned = wmemcpy(expected + start, source, count);
 } else if (operation == 1) {
  returned = wmemmove(expected + start, source, count);
 } else {
  returned = wmemset(expected + start, character, count);
 }
 expected_errno = errno;
 errno = EDOM;
 return returned == expected + start;
}

// Observe the raw result, full destination and guards without obtaining another Wove loan.
bool wide_observe(wchar_t *result) {
 const int actual_errno = errno;
 return result == original + original_start && actual_errno == expected_errno &&
  wmemcmp(original, expected, original_length) == 0;
}

// Capture the real nullable interior result for an original shared input and native count.
bool wide_search_prepare(const wchar_t *source, size_t width, wchar_t character, size_t count) {
 // Never let the reference call read beyond its initialized fixture-owned elements.
 if (count > width) {
  return false;
 }
 errno = EDOM;
 expected_pointer = wmemchr(source, character, count);
 expected_errno = errno;
 errno = EDOM;
 return true;
}

// Preserve pointer identity and errno for found, missing and zero-count searches.
bool wide_search_observe(wchar_t *result) {
 return result == expected_pointer && errno == expected_errno;
}

// Obtain the actual target-native maximum without assuming size_t's width.
size_t wide_huge_count(void) { return SIZE_MAX; }
