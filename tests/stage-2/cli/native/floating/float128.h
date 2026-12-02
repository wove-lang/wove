/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_TEST_FLOAT128_H
#define WOVE_TEST_FLOAT128_H
#include <float.h>
#include <math.h>
#include <stdio.h>
#include "binary128.h"

/* Recorded Clang/glibc facts select binary128 data on these two little-endian targets.
   This is a test representation choice, never Wove alias equivalence or a bridge audit. */
#if (!defined(__x86_64__) && !defined(__aarch64__)) || __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#error "Float128 test data needs recorded native format facts for this target"
#endif

enum { fixture_f128_count = fixture_binary128_count };

/* The selected native Float128 interchange object has sixteen semantic bytes and no tail padding. */
static inline bool fixture_f128_storage(void)
{
	return sizeof(_Float128) == 16 && _Alignof(_Float128) == 16 && FLT_RADIX == 2;
}

/* Construct the actual native object without narrowing through another floating type. */
static inline bool fixture_f128_seed(_Float128 *output, int index)
{
	unsigned char storage[16];
	/* Reject unsupported storage or a corpus index before copying the complete object. */
	if (!fixture_f128_storage() || !fixture_binary128_seed(storage, index)) {
		return false;
	}
	memcpy(output, storage, sizeof(storage));
	return true;
}

/* Compare all binary128 semantic bits and the native classification and sign. */
static inline bool fixture_f128_same(const void *actual, const void *expected)
{
	_Float128 left, right;
	memcpy(&left, actual, sizeof(left));
	memcpy(&right, expected, sizeof(right));
	return memcmp(actual, expected, sizeof(left)) == 0
		&& fpclassify(left) == fpclassify(right) && !!signbit(left) == !!signbit(right);
}

/* Emit native semantic bytes without a numeric conversion or NaN evaluation. */
static inline void fixture_f128_dump(const void *value)
{
	const unsigned char *bytes = value;
	/* Every byte of the recorded native interchange object is meaningful. */
	for (int index = 0; index < 16; index++) {
		fprintf(stderr, "%02x", bytes[index]);
	}
}

/* Confirm exact copies match while adjacent finite binary128 values remain distinguishable. */
static inline bool fixture_f128_comparison_control(void)
{
	_Float128 left, right, changed;
	/* Ordinary finite seeds keep comparison controls independent of NaN evaluation effects. */
	if (!fixture_f128_seed(&left, 16) || !fixture_f128_seed(&changed, 18)) {
		return false;
	}
	memcpy(&right, &left, sizeof(right));
	return fixture_f128_same(&left, &right) && !fixture_f128_same(&left, &changed);
}
#endif
