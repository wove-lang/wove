// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_STRING_COPY_ORACLE_H
#define WOVE_STRING_COPY_ORACLE_H
#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static const char *copy_destination;
static const char *copy_source;
static size_t copy_destination_length;
static size_t copy_source_length;
static size_t copy_result_offset;
static char copy_expected_destination[8];
static char copy_expected_source[6];
static int copy_expected_errno;
static unsigned copy_effects;
// Replay the selected original native API into independent output using the original terminated source.
static inline bool copy_prepare(const char *destination, size_t length, size_t start,
 const char *source, size_t width) {
 // Bound only the fixture snapshots; the prepared native reference has a genuine source terminator.
 if (length > sizeof copy_expected_destination || width > sizeof copy_expected_source || start >= length) { return false; }
 copy_destination = destination; copy_source = source;
 copy_destination_length = length; copy_source_length = width;
 (void)memcpy(copy_expected_destination, destination, length);
 (void)memcpy(copy_expected_source, source, width);
 errno = EDOM;
 // Keep optional native visibility independent while selecting the matching original reference API.
#ifdef WOVE_TEST_COPY_END
 char *returned = stpcpy(copy_expected_destination + start, source);
#else
 char *returned = strcpy(copy_expected_destination + start, source);
#endif
 copy_result_offset = (size_t)(returned - copy_expected_destination);
 copy_expected_errno = errno; errno = EDOM; copy_effects = 0;
 return true;
}
// Observe both original argument effects exactly once and in destination/source order, including rejected views.
static inline uint32_t copy_index(uint32_t ordinal) {
 static const char labels[] = "DS";
 if (ordinal != copy_effects || ordinal > 1) { return 0; }
 ++copy_effects; (void)putchar(labels[ordinal]); return 1;
}
// Check the exact native destination-derived pointer, complete output/guards and errno after source retirement.
static inline bool copy_result(char *result) {
 return result == copy_destination + copy_result_offset && errno == copy_expected_errno &&
  memcmp(copy_destination, copy_expected_destination, copy_destination_length) == 0;
}
// Compare the source before its owner retires and distinguish returning calls from fatal extent controls.
static inline bool copy_observe(char *result) {
 bool valid = copy_result(result) && copy_effects == 2 &&
  memcmp(copy_source, copy_expected_source, copy_source_length) == 0;
 if (valid) { (void)putchar('A'); }
 return valid;
}
#endif
