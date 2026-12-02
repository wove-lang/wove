/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#include "decimal-boundary-names.h"
#define main decimal_fixture_entry
#include "decimal-generated.c"
#undef main

#include <limits.h>
#include <string.h>

/* A wide logical descriptor exercises count comparisons with only a tiny written prefix. */
static int check_wide_capacity(void) {
	uint8_t bytes[84];
	memset(bytes, 0xa5, sizeof(bytes));
	wvrt_mut_slice output = {bytes + 1, UINT32_MAX, 1};
	if (WOVE_DECIMAL_U256(output, 0, (wvrt_u256)0) != 1 || bytes[1] != '0') { return 1; }
	/* All bytes beyond the one-digit result remain outside the actual write. */
	for (size_t i = 0; i < sizeof(bytes); ++i) {
		if (i != 1 && bytes[i] != 0xa5) { return 2; }
	}
	memset(bytes, 0xa5, sizeof(bytes));
	if (WOVE_DECIMAL_I256(output, 0, -(wvrt_i256)1) != 2 || bytes[1] != '-' || bytes[2] != '1') {
		return 3;
	}
	/* Signed formatting also preserves both sentinels and the unwritten suffix. */
	for (size_t i = 0; i < sizeof(bytes); ++i) {
		if (i != 1 && i != 2 && bytes[i] != 0xa5) { return 4; }
	}
	return 0;
}

/* Invalid signed cursors must fail before touching a deliberately absent backing pointer. */
static int check_cursor_guards(void) {
	const int32_t offsets[] = {INT32_MIN, -1, INT32_MAX};
	wvrt_mut_slice absent = {NULL, UINT32_MAX, 1};
	/* Each rejected cursor must preserve the inherited -1 result for both signednesses. */
	for (size_t i = 0; i < sizeof(offsets) / sizeof(offsets[0]); ++i) {
		if (WOVE_DECIMAL_U256(absent, offsets[i], (wvrt_u256)0) != -1 ||
			WOVE_DECIMAL_I256(absent, offsets[i], -(wvrt_i256)1) != -1) { return 5; }
	}
	wvrt_mut_slice empty = {NULL, 0, 1};
	if (WOVE_DECIMAL_U256(empty, INT32_MAX - 1, (wvrt_u256)0) != -1) { return 6; }
	return 0;
}

/* Exercise actual generated formatter functions without allocating a large backing array. */
int main(void) {
	int result = check_wide_capacity();
	if (result != 0) { return result; }
	result = check_cursor_guards();
	return result == 0 ? 42 : result;
}
