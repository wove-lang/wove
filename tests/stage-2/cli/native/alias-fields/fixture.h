// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_TEST_ALIAS_FIELDS_H
#define WOVE_TEST_ALIAS_FIELDS_H
#include <stddef.h>
#include <stdint.h>
typedef size_t fixture_count;
typedef size_t fixture_other;
typedef ptrdiff_t fixture_delta;

// Supply a target-sized value that exceeds u32 when the selected size_t can hold it.
static inline fixture_count fixture_count_value(void) {
#if SIZE_MAX > UINT32_MAX
	return (fixture_count)UINT32_MAX + (fixture_count)42;
#else
	return (fixture_count)42;
#endif
}

// Keep the expected width and representation in the native frontend's domain.
static inline int fixture_count_matches(fixture_count value) {
	return value == fixture_count_value();
}
#endif
