// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include "oracle.h"
#include <errno.h>
#include <string.h>

static const unsigned char *original;
static size_t original_length;
static size_t original_result_start;
static unsigned char expected[16];
static int expected_errno;

// Compute independent native effects before the original destination is exclusively borrowed.
bool write_prepare(const unsigned char *destination, size_t length, size_t start,
 const unsigned char *source, size_t width, size_t count, int32_t operation,
 int32_t character) {
 // Keep every reference operation within fixture-owned capacity and declared views.
 if (length > sizeof expected || start > length || count > length - start ||
     ((operation < 2 || operation == 6) && count > width)) {
  return false;
 }
 original = destination;
 original_length = length;
 original_result_start = start + (operation == 6 ? count : 0);
 memcpy(expected, destination, length);
 errno = EDOM;
 void *returned;
 // Compare the actual native API under the same operands, including its incoming errno.
 if (operation == 0) {
  returned = memcpy(expected + start, source, count);
 } else if (operation == 1) {
  returned = memmove(expected + start, source, count);
#if defined(WOVE_MEMORY_END_COPY)
 } else if (operation == 6) {
  returned = mempcpy(expected + start, source, count);
#endif
 } else {
 // Select the actual explicit-write reference only in its independently available native contexts.
#if defined(WOVE_MEMORY_EXPLICIT_FILL)
  returned = memset_explicit(expected + start, character, count);
#else
  returned = memset(expected + start, character, count);
#endif
 }
 expected_errno = errno;
 errno = EDOM;
 return returned == expected + original_result_start;
}

// Observe pointer identity, guard bytes, written bytes and errno without a second Wove source loan.
bool write_observe(void *result) {
 const int actual_errno = errno;
 return result == original + original_result_start && actual_errno == expected_errno &&
  memcmp(original, expected, original_length) == 0;
}

// Produce the target-native maximum count without presuming the width of size_t.
size_t write_huge_count(void) { return SIZE_MAX; }

// Produce a native count whose high bits detect narrowing, or the native maximum on narrower targets.
size_t write_high_count(void) {
 return SIZE_MAX > UINT32_MAX ? (size_t)UINT32_MAX + 1 : SIZE_MAX;
}
