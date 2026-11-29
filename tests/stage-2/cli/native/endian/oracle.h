// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_TEST_ENDIAN_ORACLE_H
#define WOVE_TEST_ENDIAN_ORACLE_H

#include <stdbool.h>
#include <stdint.h>
#include <endian.h>

#define CHECK_ENDIAN_TYPE(expression, type) \
	_Static_assert(_Generic((expression), type: 1, default: 0), #expression " native type")

CHECK_ENDIAN_TYPE(BIG_ENDIAN, int);
CHECK_ENDIAN_TYPE(LITTLE_ENDIAN, int);
CHECK_ENDIAN_TYPE(BYTE_ORDER, int);
CHECK_ENDIAN_TYPE(PDP_ENDIAN, int);

CHECK_ENDIAN_TYPE(htobe16((uint16_t)0), uint16_t);
CHECK_ENDIAN_TYPE(htole16((uint16_t)0), uint16_t);
CHECK_ENDIAN_TYPE(be16toh((uint16_t)0), uint16_t);
CHECK_ENDIAN_TYPE(le16toh((uint16_t)0), uint16_t);

CHECK_ENDIAN_TYPE(htobe32((uint32_t)0), uint32_t);
CHECK_ENDIAN_TYPE(htole32((uint32_t)0), uint32_t);
CHECK_ENDIAN_TYPE(be32toh((uint32_t)0), uint32_t);
CHECK_ENDIAN_TYPE(le32toh((uint32_t)0), uint32_t);

CHECK_ENDIAN_TYPE(htobe64((uint64_t)0), uint64_t);
CHECK_ENDIAN_TYPE(htole64((uint64_t)0), uint64_t);
CHECK_ENDIAN_TYPE(be64toh((uint64_t)0), uint64_t);
CHECK_ENDIAN_TYPE(le64toh((uint64_t)0), uint64_t);

#undef CHECK_ENDIAN_TYPE

// Compare the Wove constants with the public definitions from the selected header.
static inline bool endian_constants(int32_t big, int32_t little, int32_t host, int32_t pdp)
{
	return big == BIG_ENDIAN && little == LITTLE_ENDIAN && host == BYTE_ORDER && pdp == PDP_ENDIAN;
}

// Compare the four conversion directions for the native 16-bit type.
static inline bool endian_16(uint16_t bits, uint16_t big, uint16_t little,
	uint16_t from_big, uint16_t from_little)
{
	return big == htobe16(bits) && little == htole16(bits)
		&& from_big == be16toh(bits) && from_little == le16toh(bits);
}

// Compare the four conversion directions for the native 32-bit type.
static inline bool endian_32(uint32_t bits, uint32_t big, uint32_t little,
	uint32_t from_big, uint32_t from_little)
{
	return big == htobe32(bits) && little == htole32(bits)
		&& from_big == be32toh(bits) && from_little == le32toh(bits);
}

// Compare the four conversion directions for the native 64-bit type.
static inline bool endian_64(uint64_t bits, uint64_t big, uint64_t little,
	uint64_t from_big, uint64_t from_little)
{
	return big == htobe64(bits) && little == htole64(bits)
		&& from_big == be64toh(bits) && from_little == le64toh(bits);
}

#endif
