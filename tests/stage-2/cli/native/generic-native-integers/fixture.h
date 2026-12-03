// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_TEST_GENERIC_NATIVE_INTEGERS_H
#define WOVE_TEST_GENERIC_NATIVE_INTEGERS_H
#include <stddef.h>
#include <stdint.h>

typedef size_t fixture_count;
typedef size_t fixture_other;
typedef ptrdiff_t fixture_delta;

// Keep foreign record-view rejection separate from native integer argument support.
struct fixture_record { fixture_count value; };

// Select a value above u32 whenever the target-sized native type can hold it.
static inline fixture_count fixture_count_value(void) {
#if SIZE_MAX > UINT32_MAX
	return (fixture_count)UINT32_MAX + (fixture_count)42;
#else
	return (fixture_count)42;
#endif
}

// Keep native width and exact value expectations in the C frontend's domain.
static inline int fixture_count_matches(fixture_count value) {
	return value == fixture_count_value();
}

// Exercise the negative domain of the target's signed pointer-difference type.
static inline fixture_delta fixture_diff_value(void) {
	return (fixture_delta)-7;
}

// Verify signedness survives generic parameter, result, aggregate and copy paths.
static inline int fixture_diff_matches(fixture_delta value) {
	return value == fixture_diff_value();
}
#endif
