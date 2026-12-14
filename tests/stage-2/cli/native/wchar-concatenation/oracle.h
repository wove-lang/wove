// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_CONCAT_ORACLE_H
#define WOVE_CONCAT_ORACLE_H
#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
typedef wchar_t concat_element;
static const concat_element *concat_destination;
static const concat_element *concat_source;
static size_t concat_destination_length;
static size_t concat_source_length;
static concat_element concat_expected_destination[8];
static concat_element concat_expected_source[6];
static int concat_expected_errno;
static unsigned concat_effects;

// Replay the original native API into independent complete storage, preserving errno and its start result.
static inline bool concat_prepare(const concat_element *destination, size_t length,
 const concat_element *source, size_t width, size_t count) {
 // Snapshots are fixture-owned; every native reference source is physically terminated.
 if (length != 8 || width != 6) { return false; }
 concat_destination = destination; concat_source = source;
 concat_destination_length = length; concat_source_length = width;
 memcpy(concat_expected_destination, destination, length * sizeof *destination);
 memcpy(concat_expected_source, source, width * sizeof *source);
 errno = EDOM;
#ifdef WOVE_TEST_APPEND_COUNTED
 concat_element *returned = wcsncat(concat_expected_destination + 1, concat_expected_source + 1, count);
#else
 (void)count;
 concat_element *returned = wcscat(concat_expected_destination + 1, concat_expected_source + 1);
#endif
 concat_expected_errno = errno; errno = EDOM; concat_effects = 0;
 return returned == concat_expected_destination + 1;
}

// Reset only observable effects before fatal logical-view guards; no reference call uses invalid views.
static inline void concat_begin(void) { concat_effects = 0; }

// Observe original destination and source argument effects once, before any guard or native call.
static inline uint32_t concat_index(uint32_t ordinal) {
 static const char labels[] = "DS";
 // A duplicate or reordered evaluation must fail independently of the library output.
 if (ordinal != concat_effects || ordinal > 1) { return 0; }
 ++concat_effects; (void)putchar(labels[ordinal]); return 1;
}

// Preserve the complete original native count after both original view effects.
static inline size_t concat_count(size_t count) {
 // No hidden length query or count evaluation may precede either view operand.
 if (concat_effects != 2) { return 0; }
 ++concat_effects; (void)putchar('C'); return count;
}

// Derive the target's actual native size maximum without assuming an integer width.
static inline size_t concat_maximum(void) { return SIZE_MAX; }

// The actual result retains the original destination-start address, complete output/guards and native errno.
static inline bool concat_result(concat_element *result) {
 return result == concat_destination + 1 && errno == concat_expected_errno &&
  memcmp(concat_destination, concat_expected_destination, concat_destination_length * sizeof *result) == 0;
}

// Check the source while its owner is alive and distinguish successful returns from fatal guards.
static inline bool concat_observe(concat_element *result) {
#ifdef WOVE_TEST_APPEND_COUNTED
 const unsigned required_effects = 3;
#else
 const unsigned required_effects = 2;
#endif
 bool valid = concat_result(result) && concat_effects == required_effects &&
  memcmp(concat_source, concat_expected_source, concat_source_length * sizeof *result) == 0;
 // Only a fully validated native result contributes the success witness.
 if (valid) { (void)putchar('A'); }
 return valid;
}
#endif
