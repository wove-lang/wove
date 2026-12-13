// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include "oracle.h"
#include <errno.h>

static const wchar_t *original_destination;
static const wchar_t *original_source;
static size_t destination_length;
static size_t source_length;
static size_t result_offset;
static wchar_t expected_destination[8];
static wchar_t expected_source[8];
static int expected_errno;

// Run the actual reference API on independent output with the caller's original source and native count.
bool wide_copy_prepare(const wchar_t *destination, size_t length, size_t start,
 const wchar_t *source, size_t width, size_t count) {
 // Bound only the fixture snapshots/output. The fixture supplies readable original input through NUL or count.
 if (length > sizeof expected_destination / sizeof expected_destination[0] ||
     width > sizeof expected_source / sizeof expected_source[0] ||
     start > length || count > length - start) {
  return false;
 }
 original_destination = destination;
 original_source = source;
 destination_length = length;
 source_length = width;
 wmemcpy(expected_destination, destination, length);
 wmemcpy(expected_source, source, width);
 errno = EDOM;
#ifdef FIXTURE_END_COPY
 wchar_t *returned = wcpncpy(expected_destination + start, source, count);
#else
 wchar_t *returned = wcsncpy(expected_destination + start, source, count);
#endif
 result_offset = (size_t)(returned - expected_destination);
 expected_errno = errno;
 errno = EDOM;
 return true;
}

// Keep the exact original destination pointer and complete native output, including every outside guard.
bool wide_copy_result(wchar_t *result) {
 return result == original_destination + result_offset && errno == expected_errno &&
  wmemcmp(original_destination, expected_destination, destination_length) == 0;
}

// Observe the original source before the Wove caller deliberately mutates and moves its independent owner.
bool wide_copy_observe(wchar_t *result) {
 return wide_copy_result(result) && wmemcmp(original_source, expected_source, source_length) == 0;
}
