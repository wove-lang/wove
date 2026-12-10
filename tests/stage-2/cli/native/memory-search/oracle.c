// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include "oracle.h"
#include <string.h>
#include <errno.h>

// Establish the same incoming errno for the bridge call and independent native call.
void memory_prepare(void) { errno = EDOM; }
// Compare exact native result identity, count operands, character values and errno.
bool memory_observe(const void *input, size_t count, const void *needle,
 size_t width, int32_t character, int32_t operation, void *observed) {
 const int actual_errno = errno;
 const void *expected = NULL;
 (void)needle;
 (void)width;
 errno = EDOM;
 // Clang compiles only the explicitly selected native operation in this fixture.
 switch (operation) {
  case 0: expected = memchr(input, character, count); break;
#if defined(WOVE_MEMORY_REVERSE)
  case 1: expected = memrchr(input, character, count); break;
#endif
#if defined(WOVE_MEMORY_SUBSEQUENCE)
  case 2: expected = memmem(input, count, needle, width); break;
#endif
  default: return false;
 }
 return observed == expected && actual_errno == errno;
}
