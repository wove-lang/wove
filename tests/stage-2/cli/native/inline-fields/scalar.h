/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_TEST_INLINE_SCALAR_H
#define WOVE_TEST_INLINE_SCALAR_H
#include <stdint.h>
#ifndef WOVE_SCALAR_CC_BASE
#define WOVE_SCALAR_CC_BASE uint8_t
#endif
typedef WOVE_SCALAR_CC_BASE fixture_cc;
typedef int16_t fixture_signed16;
typedef uint16_t fixture_unsigned16;
typedef int32_t fixture_signed32;
typedef uint32_t fixture_unsigned32;
typedef int64_t fixture_signed64;
typedef uint64_t fixture_unsigned64;
#ifndef WOVE_SCALAR_CC_MEMBER
#define WOVE_SCALAR_CC_MEMBER fixture_cc
#endif
#ifndef WOVE_SCALAR_CC_LENGTH
#define WOVE_SCALAR_CC_LENGTH 4
#endif
typedef struct {
	uint32_t before;
	WOVE_SCALAR_CC_MEMBER cc[WOVE_SCALAR_CC_LENGTH];
	fixture_signed16 signed16[3];
	fixture_unsigned16 unsigned16[2];
	fixture_signed32 signed32[2];
	fixture_unsigned32 unsigned32[2];
	fixture_signed64 signed64[2];
	fixture_unsigned64 unsigned64[2];
	uint32_t after;
} FixtureScalarRecord;
static int fixture_scalar_sequence;
/* Mark the index evaluation without touching the lent native object. */
static inline int fixture_scalar_index(void) {
	fixture_scalar_sequence = fixture_scalar_sequence * 10 + 1;
	return 0;
}
/* Mark the later stored-value evaluation with the field's exact native typedef. */
static inline fixture_cc fixture_scalar_value(void) {
	fixture_scalar_sequence = fixture_scalar_sequence * 10 + 2;
	return (fixture_cc)42;
}
/* Expose the order once so Wove can verify both operands ran exactly once. */
static inline int fixture_scalar_order(void) {
	return fixture_scalar_sequence;
}
/* Verify native-width values and neighboring storage before mutating each original field. */
static inline int fixture_scalar_exchange(FixtureScalarRecord *record) {
	if (record->before != UINT32_C(0x12345678) || record->after != UINT32_C(0xcafefeed) ||
		record->cc[0] != (fixture_cc)42 || record->signed16[2] != -300 ||
		record->unsigned16[1] != UINT16_MAX || record->signed32[1] != INT32_MIN ||
		record->unsigned32[1] != UINT32_MAX || record->signed64[1] != -INT64_C(9223372036854775807) ||
		record->unsigned64[1] != UINT64_MAX) {
		return 1;
	}
	record->cc[0] = (fixture_cc)43;
	record->signed16[2] = -301;
	record->unsigned16[1] = UINT16_MAX - 1;
	record->signed32[1] = INT32_MIN + 1;
	record->unsigned32[1] = UINT32_MAX - 1;
	record->signed64[1] = -INT64_C(9223372036854775806);
	record->unsigned64[1] = UINT64_MAX - 1;
	return 0;
}
#endif
