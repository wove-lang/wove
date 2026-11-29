// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_TEST_BYTESWAP_ORACLE_H
#define WOVE_TEST_BYTESWAP_ORACLE_H

#include <stdbool.h>
#include <stdint.h>
#include <byteswap.h>

_Static_assert(_Generic(bswap_16((uint16_t)0), uint16_t: 1, default: 0), "bswap_16 result");

// Compare the checked call with the native bswap_16 expansion.
static inline bool fixture_bswap_16(uint16_t value, uint16_t converted)
{
	return converted == bswap_16(value);
}

_Static_assert(_Generic(bswap_32((uint32_t)0), uint32_t: 1, default: 0), "bswap_32 result");

// Compare the checked call with the native bswap_32 expansion.
static inline bool fixture_bswap_32(uint32_t value, uint32_t converted)
{
	return converted == bswap_32(value);
}

_Static_assert(_Generic(bswap_64((uint64_t)0), uint64_t: 1, default: 0), "bswap_64 result");

// Compare the checked call with the native bswap_64 expansion.
static inline bool fixture_bswap_64(uint64_t value, uint64_t converted)
{
	return converted == bswap_64(value);
}

#endif
