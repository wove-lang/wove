/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_TEST_INLINE_EXTENTS_H
#define WOVE_TEST_INLINE_EXTENTS_H
#include <stdint.h>
#ifndef WOVE_EXTENT_VALUE
#define WOVE_EXTENT_VALUE 4
#endif
#ifndef WOVE_FIELD_LENGTH
#define WOVE_FIELD_LENGTH 4
#endif
#ifndef WOVE_EXTENT_MISSING
#ifdef WOVE_EXTENT_STORAGE
static int FIXTURE_COUNT = WOVE_EXTENT_VALUE;
#elif defined(WOVE_EXTENT_ENUM)
enum { FIXTURE_COUNT = WOVE_EXTENT_VALUE };
#elif defined(WOVE_EXTENT_FUNCTION)
/* A function call is deliberately not an integer constant expression. */
static inline int fixture_extent_count(void) { return WOVE_EXTENT_VALUE; }
#define FIXTURE_COUNT fixture_extent_count()
#else
#define FIXTURE_COUNT WOVE_EXTENT_VALUE
#endif
#endif
typedef uint16_t fixture_word;
typedef uint32_t fixture_count;
typedef struct {
	uint32_t before;
	uint8_t bytes[WOVE_FIELD_LENGTH];
	fixture_word words[WOVE_FIELD_LENGTH];
	uint32_t after;
} FixtureExtentRecord;
static int fixture_extent_sequence;
/* Mark the index evaluation once, before the value operand. */
static inline int fixture_extent_index(void) {
	fixture_extent_sequence = fixture_extent_sequence * 10 + 1;
	return 0;
}
/* Mark the value evaluation after the index without touching the lent object. */
static inline uint8_t fixture_extent_value(void) {
	fixture_extent_sequence = fixture_extent_sequence * 10 + 2;
	return 42;
}
/* Expose the two-operand evaluation order. */
static inline int fixture_extent_order(void) {
	return fixture_extent_sequence;
}
/* Observe and change the last element in the original object while preserving its guards. */
static inline int fixture_extent_exchange(FixtureExtentRecord *record) {
	const unsigned last = sizeof(record->bytes) / sizeof(record->bytes[0]) - 1;
	if (record->before != UINT32_C(0x12345678) || record->after != UINT32_C(0xcafefeed) ||
		record->bytes[0] != 42 || record->bytes[last] != 41) {
		return 1;
	}
	record->bytes[last] = 43;
	return 0;
}
#endif
