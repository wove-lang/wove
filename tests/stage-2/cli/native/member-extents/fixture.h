/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_NATIVE_MEMBER_EXTENTS_H
#define WOVE_NATIVE_MEMBER_EXTENTS_H
#include <stdbool.h>
#include <stdint.h>
#ifndef FIXTURE_MEMBER_WIDTH
#define FIXTURE_MEMBER_WIDTH 3
#endif
typedef unsigned long FixtureMemberElement;
typedef struct FixtureMemberRecord {
	uint32_t before;
	unsigned char bytes[FIXTURE_MEMBER_WIDTH];
	FixtureMemberElement values[7];
	uint32_t after;
} FixtureMemberRecord;

/* Report the actual fixture member capacity without publishing a count macro. */
static inline uint32_t fixture_member_width(void) {
	return (uint32_t)(sizeof(((FixtureMemberRecord *)0)->bytes) /
		sizeof(((FixtureMemberRecord *)0)->bytes[0]));
}

/* Construct a value with the native element's original nominal representation. */
static inline FixtureMemberElement fixture_member_element(int32_t value) {
	return (FixtureMemberElement)value;
}

/* Check actual native member storage and the neighboring scalar fields. */
static inline bool fixture_member_matches(const FixtureMemberRecord *record,
		unsigned char byte, FixtureMemberElement value) {
	return record->before == UINT32_C(0x12345678) &&
		record->after == UINT32_C(0xcafefeed) &&
		record->bytes[fixture_member_width() - 1] == byte &&
		record->values[6] == value;
}
#endif
