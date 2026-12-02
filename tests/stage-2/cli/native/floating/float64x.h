/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_TEST_FLOAT64X_H
#define WOVE_TEST_FLOAT64X_H
#include <float.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Pinned Clang/glibc facts establish these two native Float64x formats.
   This selects test data, never a Wove alias-equivalence or bridge-ABI rule. */
#if defined(__x86_64__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__ && LDBL_MANT_DIG == 64 && LDBL_MAX_EXP == 16384
#define FIXTURE_F64X_SEMANTIC_BYTES 10
#define FIXTURE_F64X_X87 1
#elif defined(__aarch64__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__ && LDBL_MANT_DIG == 113 && LDBL_MAX_EXP == 16384
#define FIXTURE_F64X_SEMANTIC_BYTES 16
#define FIXTURE_F64X_X87 0
#else
#error "Float64x test data needs recorded native format facts for this target"
#endif

enum { fixture_f64x_count = 30 };

/* Confirm storage can hold the native format before any test data is copied. */
static inline bool fixture_f64x_storage(void)
{
	return sizeof(_Float64x) == 16;
}

/* Seed actual native objects with paired zeros, subnormals, boundaries, limits and NaNs. */
static inline bool fixture_f64x_seed(_Float64x *output, int index)
{
	static const uint64_t x87_significand[] = {
		0, 1, 2, UINT64_C(0x7ffffffffffffffe), UINT64_C(0x7fffffffffffffff),
		UINT64_C(0x8000000000000000), UINT64_C(0x8000000000000001), UINT64_MAX,
		UINT64_C(0x8000000000000000), UINT64_C(0x8000000000000001),
		UINT64_MAX - 1, UINT64_MAX, UINT64_C(0x8000000000000000),
		UINT64_C(0xc000000000123456), UINT64_C(0x8000000000123456)
	};
	static const uint16_t x87_exponent[] = {0,0,0,0,0,1,1,0x3ffe,0x3fff,0x3fff,0x7ffe,0x7ffe,0x7fff,0x7fff,0x7fff};
	static const uint64_t quad_low[] = {0,1,2,UINT64_MAX-1,UINT64_MAX,0,1,UINT64_MAX,0,1,UINT64_MAX-1,UINT64_MAX,0,UINT64_C(0x123456),UINT64_C(0x123456)};
	static const uint64_t quad_high[] = {
		0,0,0,UINT64_C(0x0000ffffffffffff),UINT64_C(0x0000ffffffffffff),
		UINT64_C(0x0001000000000000),UINT64_C(0x0001000000000000),UINT64_C(0x3ffeffffffffffff),
		UINT64_C(0x3fff000000000000),UINT64_C(0x3fff000000000000),
		UINT64_C(0x7ffeffffffffffff),UINT64_C(0x7ffeffffffffffff),UINT64_C(0x7fff000000000000),
		UINT64_C(0x7fff800000000000),UINT64_C(0x7fff000000000000)
	};
	/* Each adjacent pair shares a magnitude and differs only in its native sign bit. */
	if (index < 0 || index >= fixture_f64x_count || !fixture_f64x_storage()) {
		return false;
	}
	unsigned char storage[16];
	memset(storage, 0xa5, sizeof(storage));
	int magnitude = index / 2;
	bool negative = index % 2 != 0;
	/* x87 tail padding is initialized for safety but excluded from every comparison. */
	if (FIXTURE_F64X_X87) {
		uint64_t significand = x87_significand[magnitude];
		uint16_t exponent = x87_exponent[magnitude] | (negative ? 0x8000 : 0);
		memcpy(storage, &significand, sizeof(significand));
		memcpy(storage + 8, &exponent, sizeof(exponent));
	} else {
		uint64_t low = quad_low[magnitude];
		uint64_t high = quad_high[magnitude] | (negative ? UINT64_C(0x8000000000000000) : 0);
		memcpy(storage, &low, sizeof(low));
		memcpy(storage + 8, &high, sizeof(high));
	}
	memcpy(output, storage, sizeof(storage));
	return true;
}

/* Compare semantic bits and native classification/sign, never indeterminate ABI padding. */
static inline bool fixture_f64x_same(const void *actual, const void *expected)
{
	_Float64x left, right;
	memcpy(&left, actual, sizeof(left));
	memcpy(&right, expected, sizeof(right));
	return memcmp(actual, expected, FIXTURE_F64X_SEMANTIC_BYTES) == 0
		&& fpclassify(left) == fpclassify(right) && !!signbit(left) == !!signbit(right);
}

/* Report only meaningful bytes so diagnostics do not imply padding is part of the value. */
static inline void fixture_f64x_dump(const void *value)
{
	const unsigned char *bytes = value;
	/* The recorded target format supplies the meaningful byte extent. */
	for (int index = 0; index < FIXTURE_F64X_SEMANTIC_BYTES; index++) {
		fprintf(stderr, "%02x", bytes[index]);
	}
}

/* Prove the comparator ignores padding while detecting a changed semantic value. */
static inline bool fixture_f64x_comparison_control(void)
{
	_Float64x left, right, changed;
	/* Ordinary finite values keep this test independent of NaN evaluation side effects. */
	if (!fixture_f64x_seed(&left, 16) || !fixture_f64x_seed(&changed, 18)) {
		return false;
	}
	memcpy(&right, &left, sizeof(right));
	/* Deliberately different x87 padding must not affect value equality. */
	if (FIXTURE_F64X_X87) {
		memset((unsigned char *)&left + 10, 0x55, 6);
		memset((unsigned char *)&right + 10, 0xaa, 6);
	}
	return fixture_f64x_same(&left, &right) && !fixture_f64x_same(&left, &changed);
}
#endif
