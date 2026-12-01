/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#include "libdecimal-boundary.h"
#include <limits.h>
#include <string.h>

/* A wide logical descriptor exercises count comparisons with only a tiny written prefix. */
static int check_wide_capacity(void) {
	const size_t capacities[] = {(size_t)INT32_MAX + 1, UINT32_MAX};
	uint8_t bytes[84];
	/* Both signed and unsigned formatters preserve all unwritten bytes at each large count. */
	for (size_t capacity = 0; capacity < sizeof(capacities) / sizeof(capacities[0]); ++capacity) {
		memset(bytes, 0xa5, sizeof(bytes));
		int32_t written = -2;
		if (format_unsigned_zero(bytes + 1, capacities[capacity], 0, &written) != WVRT_C_EXPORT_OK ||
			written != 1 || bytes[1] != '0') { return 1; }
		/* All bytes beyond the one-digit result remain outside the actual write. */
		for (size_t i = 0; i < sizeof(bytes); ++i) {
			if (i != 1 && bytes[i] != 0xa5) { return 2; }
		}
		memset(bytes, 0xa5, sizeof(bytes));
		if (format_signed_negative_one(bytes + 1, capacities[capacity], 0, &written) != WVRT_C_EXPORT_OK ||
			written != 2 || bytes[1] != '-' || bytes[2] != '1') { return 3; }
		/* Signed formatting also preserves both sentinels and the unwritten suffix. */
		for (size_t i = 0; i < sizeof(bytes); ++i) {
			if (i != 1 && i != 2 && bytes[i] != 0xa5) { return 4; }
		}
	}
	return 0;
}

/* Invalid signed cursors fail before touching the supplied backing storage. */
static int check_cursor_guards(void) {
	const int32_t offsets[] = {INT32_MIN, -1, INT32_MAX};
	uint8_t bytes[4];
	memset(bytes, 0xa5, sizeof(bytes));
	/* Each rejected cursor preserves the inherited -1 result for both signednesses. */
	for (size_t i = 0; i < sizeof(offsets) / sizeof(offsets[0]); ++i) {
		int32_t written = -2;
		if (format_unsigned_zero(bytes, UINT32_MAX, offsets[i], &written) != WVRT_C_EXPORT_OK || written != -1 ||
			format_signed_negative_one(bytes, UINT32_MAX, offsets[i], &written) != WVRT_C_EXPORT_OK || written != -1) { return 5; }
	}
	/* No rejected cursor can modify even the first byte. */
	for (size_t i = 0; i < sizeof(bytes); ++i) {
		if (bytes[i] != 0xa5) { return 6; }
	}
	int32_t written = -2;
	if (format_unsigned_zero(NULL, 0, INT32_MAX - 1, &written) != WVRT_C_EXPORT_OK || written != -1) { return 7; }
	return 0;
}

/* Exact fits consume their entire view; short buffers retain only the completed prefix. */
static int check_small_capacity(void) {
	uint8_t bytes[] = {0xa5, 0xa5, 0xa5, 0xa5};
	int32_t written = -2;
	if (format_unsigned_zero(bytes + 1, 1, 0, &written) != WVRT_C_EXPORT_OK || written != 1 ||
		bytes[0] != 0xa5 || bytes[1] != '0' || bytes[2] != 0xa5 || bytes[3] != 0xa5) { return 8; }
	memset(bytes, 0xa5, sizeof(bytes));
	if (format_signed_negative_one(bytes + 1, 2, 0, &written) != WVRT_C_EXPORT_OK || written != 2 ||
		bytes[0] != 0xa5 || bytes[1] != '-' || bytes[2] != '1' || bytes[3] != 0xa5) { return 9; }
	memset(bytes, 0xa5, sizeof(bytes));
	if (format_signed_negative_one(bytes + 1, 1, 0, &written) != WVRT_C_EXPORT_OK || written != -1 ||
		bytes[0] != 0xa5 || bytes[1] != '-' || bytes[2] != 0xa5 || bytes[3] != 0xa5) { return 10; }
	if (format_unsigned_zero(NULL, 0, 0, &written) != WVRT_C_EXPORT_OK || written != -1) { return 11; }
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
