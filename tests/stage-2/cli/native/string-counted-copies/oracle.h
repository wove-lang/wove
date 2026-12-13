// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_COUNTED_STRING_COPY_ORACLE_H
#define WOVE_COUNTED_STRING_COPY_ORACLE_H
#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
static const char *copy_destination;
static const char *copy_source;
static size_t copy_destination_length;
static size_t copy_source_length;
static size_t copy_result_offset;
static char copy_expected_destination[8];
static char copy_expected_source[8];
static int copy_expected_errno;
// Replay the original selected native count into independent output using the original readable source.
static inline bool copy_prepare(const char *destination, size_t length, size_t start,
 const char *source, size_t width, size_t count) {
 // Bound only fixture snapshots/output; source remains readable through its first NUL or the native count.
 if (length > sizeof copy_expected_destination || width > sizeof copy_expected_source ||
     start > length || count > length - start) {
  return false;
 }
 copy_destination = destination; copy_source = source;
 copy_destination_length = length; copy_source_length = width;
 (void)memcpy(copy_expected_destination, destination, length);
 (void)memcpy(copy_expected_source, source, width);
 errno = EDOM;
 // Optional native visibility is selected by the original header and unchanged test profile.
#ifdef WOVE_TEST_COUNTED_END
 char *returned = stpncpy(copy_expected_destination + start, source, count);
#else
 char *returned = strncpy(copy_expected_destination + start, source, count);
#endif
 copy_result_offset = (size_t)(returned - copy_expected_destination);
 copy_expected_errno = errno; errno = EDOM;
 return true;
}
// Compare the native pointer position, all count-written elements/padding, complete outside guards and errno.
static inline bool copy_result(char *result) {
 return result == copy_destination + copy_result_offset && errno == copy_expected_errno &&
  memcmp(copy_destination, copy_expected_destination, copy_destination_length) == 0;
}
// Compare original source bytes before its owner retires while the result retains only destination.
static inline bool copy_observe(char *result) {
 return copy_result(result) && memcmp(copy_source, copy_expected_source, copy_source_length) == 0;
}
#endif
