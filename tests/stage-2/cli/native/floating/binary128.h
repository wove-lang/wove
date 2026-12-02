/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_TEST_BINARY128_H
#define WOVE_TEST_BINARY128_H
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

enum { fixture_binary128_count = 30 };

/* Supply paired binary128 magnitudes without evaluating their NaNs or choosing a Wove type. */
static inline bool fixture_binary128_seed(unsigned char storage[16], int index)
{
	static const uint64_t low_bits[] = {0,1,2,UINT64_MAX-1,UINT64_MAX,0,1,UINT64_MAX,0,1,UINT64_MAX-1,UINT64_MAX,0,UINT64_C(0x123456),UINT64_C(0x123456)};
	static const uint64_t high_bits[] = {
		0,0,0,UINT64_C(0x0000ffffffffffff),UINT64_C(0x0000ffffffffffff),
		UINT64_C(0x0001000000000000),UINT64_C(0x0001000000000000),UINT64_C(0x3ffeffffffffffff),
		UINT64_C(0x3fff000000000000),UINT64_C(0x3fff000000000000),
		UINT64_C(0x7ffeffffffffffff),UINT64_C(0x7ffeffffffffffff),UINT64_C(0x7fff000000000000),
		UINT64_C(0x7fff800000000000),UINT64_C(0x7fff000000000000)
	};
	/* Each adjacent pair shares a magnitude and differs only in its sign bit. */
	if (index < 0 || index >= fixture_binary128_count) {
		return false;
	}
	int magnitude = index / 2;
	uint64_t low = low_bits[magnitude];
	uint64_t high = high_bits[magnitude] | (index % 2 ? UINT64_C(0x8000000000000000) : 0);
	memcpy(storage, &low, sizeof(low));
	memcpy(storage + 8, &high, sizeof(high));
	return true;
}
#endif
