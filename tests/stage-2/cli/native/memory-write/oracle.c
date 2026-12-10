// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include "oracle.h"
#include <errno.h>
#include <string.h>

static const unsigned char *original;
static size_t original_length;
static size_t original_start;
static unsigned char expected[16];
static int expected_errno;

// Compute independent native effects before the original destination is exclusively borrowed.
bool write_prepare(const unsigned char *destination, size_t length, size_t start,
 const unsigned char *source, size_t width, size_t count, int32_t operation,
 int32_t character) {
 // Keep every reference operation within fixture-owned capacity and declared views.
 if (length > sizeof expected || start > length || count > length - start ||
     (operation < 2 && count > width)) {
  return false;
 }
 original = destination;
 original_length = length;
 original_start = start;
 memcpy(expected, destination, length);
 errno = EDOM;
 void *returned;
 // Compare the actual native API under the same operands, including its incoming errno.
 if (operation == 0) {
  returned = memcpy(expected + start, source, count);
 } else if (operation == 1) {
  returned = memmove(expected + start, source, count);
 } else {
  returned = memset(expected + start, character, count);
 }
 expected_errno = errno;
 errno = EDOM;
 return returned == expected + start;
}

// Observe pointer identity, guard bytes, written bytes and errno without a second Wove source loan.
bool write_observe(void *result) {
 const int actual_errno = errno;
 return result == original + original_start && actual_errno == expected_errno &&
  memcmp(original, expected, original_length) == 0;
}

// Produce the target-native maximum count without presuming the width of size_t.
size_t write_huge_count(void) { return SIZE_MAX; }
