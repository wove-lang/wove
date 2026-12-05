// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <stdint.h>

typedef uint64_t fixture_count;

// Produce an ordinary value without granting it any ownership semantics.
static inline fixture_count fixture_new_count(void) {
	return UINT64_C(0);
}

// Mutate the caller's exact native object through the helper's exclusive loan.
static inline void fixture_fill_count(fixture_count *value) {
	*value = UINT64_C(4294967313);
}

// Observe the original full-width storage through a read-only native pointer.
static inline int32_t fixture_read_count(const fixture_count *value) {
	return *value == UINT64_C(4294967313) ? INT32_C(42) : INT32_C(1);
}
