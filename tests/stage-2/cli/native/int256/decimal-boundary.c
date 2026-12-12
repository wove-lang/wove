/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#include "libdecimal-boundary.h"
#include <limits.h>
#include <string.h>

/* A wide logical descriptor exercises count comparisons with only a tiny written prefix. */
static int check_wide_capacity(void) {
	const size_t capacities[] = {(size_t)INT32_MAX + 1, UINT32_MAX};
	/* The assertion slot precedes the forward view, preserving the native export non-overlap contract. */
	struct { bool verified; uint8_t bytes[84]; } buffer;
	/* Both signed and unsigned formatters preserve all unwritten bytes at each large count. */
	for (size_t capacity = 0; capacity < sizeof(capacities) / sizeof(capacities[0]); ++capacity) {
		memset(buffer.bytes, 0xa5, sizeof(buffer.bytes));
		buffer.verified = false;
		/* A one-digit result writes only the first byte of either wide descriptor. */
		if (format_unsigned_zero(buffer.bytes + 1, capacities[capacity], &buffer.verified, 1) != WVRT_C_EXPORT_OK ||
			!buffer.verified || buffer.bytes[1] != '0') { return 1; }
		/* All bytes beyond the one-digit result remain outside the actual write. */
		for (size_t i = 0; i < sizeof(buffer.bytes); ++i) {
			if (i != 1 && buffer.bytes[i] != 0xa5) { return 2; }
		}
		memset(buffer.bytes, 0xa5, sizeof(buffer.bytes));
		/* A signed result writes its sign and digit without narrowing the view's capacity. */
		if (format_signed_negative_one(buffer.bytes + 1, capacities[capacity], &buffer.verified, 1) != WVRT_C_EXPORT_OK ||
			!buffer.verified || buffer.bytes[1] != '-' || buffer.bytes[2] != '1') { return 3; }
		/* Signed formatting also preserves both sentinels and the unwritten suffix. */
		for (size_t i = 0; i < sizeof(buffer.bytes); ++i) {
			if (i != 1 && i != 2 && buffer.bytes[i] != 0xa5) { return 4; }
		}
	}
	return 0;
}

/* Failed cursors and positions outside a view reject before touching backing storage. */
static int check_cursor_guards(void) {
	const uint32_t offsets[] = {INT32_MAX, (uint32_t)INT32_MAX + 1, UINT32_MAX};
	/* The assertion slot precedes every logical output view, including the deliberately wide descriptor. */
	struct { bool verified; uint8_t bytes[4]; } buffer;
	memset(buffer.bytes, 0xa5, sizeof(buffer.bytes));
	/* Prior failure propagates at every position; valid high positions reject only against an empty view. */
	for (size_t i = 0; i < sizeof(offsets) / sizeof(offsets[0]); ++i) {
		buffer.verified = false;
		/* Failure is explicit and must stop both writers before any potentially large index. */
		if (preserve_unsigned_zero(buffer.bytes, UINT32_MAX, &buffer.verified, 1) != WVRT_C_EXPORT_OK ||
			!buffer.verified ||
			preserve_signed_negative_one(buffer.bytes, UINT32_MAX, &buffer.verified, 1) != WVRT_C_EXPORT_OK ||
			!buffer.verified) { return 5; }
		/* These unsigned positions are valid values but are outside a zero-capacity view. */
		if (reject_unsigned_zero(NULL, 0, offsets[i], &buffer.verified, 1) != WVRT_C_EXPORT_OK ||
			!buffer.verified ||
			reject_signed_negative_one(NULL, 0, offsets[i], &buffer.verified, 1) != WVRT_C_EXPORT_OK ||
			!buffer.verified) { return 5; }
	}
	/* No rejected cursor can modify even the first byte. */
	for (size_t i = 0; i < sizeof(buffer.bytes); ++i) {
		if (buffer.bytes[i] != 0xa5) { return 6; }
	}
	/* UINT32_MAX is the endpoint, rather than a writable index, of the largest allowed view. */
	if (reject_unsigned_zero(buffer.bytes, UINT32_MAX, UINT32_MAX, &buffer.verified, 1) != WVRT_C_EXPORT_OK ||
		!buffer.verified ||
		reject_signed_negative_one(buffer.bytes, UINT32_MAX, UINT32_MAX, &buffer.verified, 1) != WVRT_C_EXPORT_OK ||
		!buffer.verified) { return 7; }
	/* Endpoint rejection also leaves the original sentinel bytes intact. */
	for (size_t i = 0; i < sizeof(buffer.bytes); ++i) {
		if (buffer.bytes[i] != 0xa5) { return 7; }
	}
	return 0;
}

/* Exact fits consume their entire view; short buffers retain only the completed prefix. */
static int check_small_capacity(void) {
	struct { bool verified; uint8_t bytes[4]; } buffer;
	memset(buffer.bytes, 0xa5, sizeof(buffer.bytes));
	buffer.verified = false;
	/* The unsigned digit exactly fills its view without touching either sentinel. */
	if (format_unsigned_zero(buffer.bytes + 1, 1, &buffer.verified, 1) != WVRT_C_EXPORT_OK ||
		!buffer.verified ||
		buffer.bytes[0] != 0xa5 || buffer.bytes[1] != '0' || buffer.bytes[2] != 0xa5 || buffer.bytes[3] != 0xa5) { return 8; }
	memset(buffer.bytes, 0xa5, sizeof(buffer.bytes));
	/* The signed value also reports its exact completed length. */
	if (format_signed_negative_one(buffer.bytes + 1, 2, &buffer.verified, 1) != WVRT_C_EXPORT_OK ||
		!buffer.verified ||
		buffer.bytes[0] != 0xa5 || buffer.bytes[1] != '-' || buffer.bytes[2] != '1' || buffer.bytes[3] != 0xa5) { return 9; }
	memset(buffer.bytes, 0xa5, sizeof(buffer.bytes));
	/* A short signed write retains its sign but reports explicit failure. */
	if (reject_signed_negative_one(buffer.bytes + 1, 1, 0, &buffer.verified, 1) != WVRT_C_EXPORT_OK ||
		!buffer.verified ||
		buffer.bytes[0] != 0xa5 || buffer.bytes[1] != '-' || buffer.bytes[2] != 0xa5 || buffer.bytes[3] != 0xa5) { return 10; }
	/* An empty descriptor cannot accept even the one-digit unsigned result. */
	if (reject_unsigned_zero(NULL, 0, 0, &buffer.verified, 1) != WVRT_C_EXPORT_OK || !buffer.verified) { return 11; }
	return 0;
}

/* Exercise the production formatters through their declared test exports. */
int main(void) {
	int result = check_wide_capacity();
	if (result != 0) { return result; }
	result = check_cursor_guards();
	if (result != 0) { return result; }
	result = check_small_capacity();
	return result == 0 ? 42 : result;
}
