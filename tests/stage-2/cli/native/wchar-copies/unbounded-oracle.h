// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_UNBOUNDED_COPY_ORACLE_H
#define WOVE_UNBOUNDED_COPY_ORACLE_H
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <wchar.h>
static const wchar_t *unbounded_destination;
static const wchar_t *unbounded_source;
static size_t unbounded_destination_length;
static size_t unbounded_source_length;
static size_t unbounded_result_offset;
static wchar_t unbounded_expected_destination[8];
static wchar_t unbounded_expected_source[8];
static int unbounded_expected_errno;
static unsigned unbounded_effects;
// Use real original source and independent destination storage for the selected native reference API.
static inline bool unbounded_prepare(const wchar_t *destination, size_t length, size_t start,
 const wchar_t *source, size_t width) {
 // Bound only the fixture's independent snapshots; the prepared reference source is genuinely terminated.
 if (length > 8 || width > 8 || start >= length) { return false; }
 unbounded_destination = destination; unbounded_source = source;
 unbounded_destination_length = length; unbounded_source_length = width;
 (void)wmemcpy(unbounded_expected_destination, destination, length);
 (void)wmemcpy(unbounded_expected_source, source, width);
 errno = EDOM;
#ifdef WOVE_TEST_UNBOUNDED_END
 wchar_t *returned = wcpcpy(unbounded_expected_destination + start, source);
#else
 wchar_t *returned = wcscpy(unbounded_expected_destination + start, source);
#endif
 unbounded_result_offset = (size_t)(returned - unbounded_expected_destination);
 unbounded_expected_errno = errno; errno = EDOM; unbounded_effects = 0;
 return true;
}
// Measure the suffix from the reference pointer, including the end-copy case.
static inline size_t unbounded_suffix_length(void) {
 return wcslen(unbounded_expected_destination + unbounded_result_offset);
}
// Both original actual effects finish exactly once, in destination/source order, even before a rejected extent.
static inline uint32_t unbounded_index(uint32_t ordinal) {
 static const char labels[] = "DS";
 if (ordinal != unbounded_effects || ordinal > 1) { return 0; }
 ++unbounded_effects; (void)putchar(labels[ordinal]); return 1;
}
// Retain the exact selected native pointer offset, full destination and guards after the source owner retires.
static inline bool unbounded_result(wchar_t *result) {
 return result == unbounded_destination + unbounded_result_offset && errno == unbounded_expected_errno &&
  wmemcmp(unbounded_destination, unbounded_expected_destination, unbounded_destination_length) == 0;
}
// Observe unchanged original input and selected native result before the caller mutates and retires its source.
static inline bool unbounded_observe(wchar_t *result) {
 bool valid = unbounded_result(result) && unbounded_effects == 2 &&
  wmemcmp(unbounded_source, unbounded_expected_source, unbounded_source_length) == 0;
 // A returning native call has a distinct marker; fatal extent controls must stop before reaching it.
 if (valid) { (void)putchar('A'); }
 return valid;
}
#endif
