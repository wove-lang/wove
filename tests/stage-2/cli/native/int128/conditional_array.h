// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stdint.h>
#include <stdio.h>

__extension__ typedef unsigned __int128 conditional_u128;
__extension__ typedef __int128 conditional_i128;

// Every count is benign if a missing guard reaches the fixture.
static inline int32_t conditional_unsigned(const int32_t *data, conditional_u128 count) {
	if (data || count != 0) { puts("UNEXPECTED TARGET ENTRY"); }
	return 17;
}

// A negative value with zero low 64 bits must not become an accepted zero.
static inline int32_t conditional_signed(const int32_t *data, conditional_i128 count) {
	if (data || count != 0) { puts("UNEXPECTED TARGET ENTRY"); }
	return 23;
}
