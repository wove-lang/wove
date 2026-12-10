// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_STDLIB_SCALAR_FOLLOWONS_ORACLE_H
#define WOVE_STDLIB_SCALAR_FOLLOWONS_ORACLE_H
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <limits.h>
#include <string.h>

#ifdef WOVE_TEST_L64A
// Compare public text against a separate native call with the original long value.
static inline bool fixture_l64a_matches(long value, const unsigned char *text, int32_t count) {
 const char *native = l64a(value);
 return native != NULL && count >= 0 && strlen(native) == (size_t)count
  && (count == 0 || memcmp(native, text, (size_t)count) == 0);
}
// Exercise native low-word truncation only when the target long can hold the high word.
static inline long fixture_l64a_wide_value(void) {
#if LONG_MAX > 2147483647L
 return 4294967419L;
#else
 return 123L;
#endif
}
// Change libc's native output storage without touching an earlier owned Wove snapshot.
static inline void fixture_l64a_overwrite(void) { (void)l64a(4095L); }
#endif

#ifdef WOVE_TEST_SRANDDEV
// Preserve the native rand domain without making probabilistic claims about reseeding.
static inline bool fixture_rand_valid(int value) { return value >= 0 && value <= RAND_MAX; }
#endif
#endif
