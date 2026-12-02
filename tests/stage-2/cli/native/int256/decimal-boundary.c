/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#include "libdecimal-boundary.h"
#include <limits.h>
#include <string.h>

/* A wide logical descriptor exercises count comparisons with only a tiny written prefix. */
static int check_wide_capacity(void) {
	const size_t capacities[] = {(size_t)INT32_MAX + 1, UINT32_MAX};
	/* The result precedes the forward view, so export overlap checks cannot mask the formatter. */
	struct { int32_t written; uint8_t bytes[84]; } buffer;
	/* Both signed and unsigned formatters preserve all unwritten bytes at each large count. */
	for (size_t capacity = 0; capacity < sizeof(capacities) / sizeof(capacities[0]); ++capacity) {
		memset(buffer.bytes, 0xa5, sizeof(buffer.bytes));
		buffer.written = -2;
		if (format_unsigned_zero(buffer.bytes + 1, capacities[capacity], 0, &buffer.written) != WVRT_C_EXPORT_OK ||
			buffer.written != 1 || buffer.bytes[1] != '0') { return 1; }
		/* All bytes beyond the one-digit result remain outside the actual write. */
		for (size_t i = 0; i < sizeof(buffer.bytes); ++i) {
			if (i != 1 && buffer.bytes[i] != 0xa5) { return 2; }
		}
		memset(buffer.bytes, 0xa5, sizeof(buffer.bytes));
		if (format_signed_negative_one(buffer.bytes + 1, capacities[capacity], 0, &buffer.written) != WVRT_C_EXPORT_OK ||
			buffer.written != 2 || buffer.bytes[1] != '-' || buffer.bytes[2] != '1') { return 3; }
		/* Signed formatting also preserves both sentinels and the unwritten suffix. */
		for (size_t i = 0; i < sizeof(buffer.bytes); ++i) {
			if (i != 1 && i != 2 && buffer.bytes[i] != 0xa5) { return 4; }
		}
	}
	return 0;
}

/* Invalid signed cursors fail before touching the supplied backing storage. */
static int check_cursor_guards(void) {
	const int32_t offsets[] = {INT32_MIN, -1, INT32_MAX};
	/* The result precedes the forward view, so export overlap checks cannot mask the formatter. */
	struct { int32_t written; uint8_t bytes[4]; } buffer;
	memset(buffer.bytes, 0xa5, sizeof(buffer.bytes));
	/* Each rejected cursor preserves the inherited -1 result for both signednesses. */
	for (size_t i = 0; i < sizeof(offsets) / sizeof(offsets[0]); ++i) {
		buffer.written = -2;
		if (format_unsigned_zero(buffer.bytes, UINT32_MAX, offsets[i], &buffer.written) != WVRT_C_EXPORT_OK || buffer.written != -1 ||
			format_signed_negative_one(buffer.bytes, UINT32_MAX, offsets[i], &buffer.written) != WVRT_C_EXPORT_OK || buffer.written != -1) { return 5; }
	}
	/* No rejected cursor can modify even the first byte. */
	for (size_t i = 0; i < sizeof(buffer.bytes); ++i) {
		if (buffer.bytes[i] != 0xa5) { return 6; }
	}
	buffer.written = -2;
	if (format_unsigned_zero(NULL, 0, INT32_MAX - 1, &buffer.written) != WVRT_C_EXPORT_OK || buffer.written != -1) { return 7; }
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
