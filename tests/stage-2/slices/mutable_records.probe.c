// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include "wove_runtime.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

typedef struct {
	uint32_t wgm0_kind;
	int32_t wgm0_start;
	_Bool wgm0_ready;
	uint8_t wgm0_flag;
} wgr_19pwuaRYPmV7XTUPE_Token;

#undef main
int wove_emitted_main(int argc, char **argv);
wgr_19pwuaRYPmV7XTUPE_Token wgf_19pwuaRYPmV7XTUPE_replace_token(wvrt_mut_slice view, int32_t index, wgr_19pwuaRYPmV7XTUPE_Token value);

// Print every field of a copy or backing record without truncating its scalar values.
static void print_token(wgr_19pwuaRYPmV7XTUPE_Token value) {
	printf(" %" PRIu32 " %" PRId32 " %d %u", value.wgm0_kind, value.wgm0_start,
		value.wgm0_ready, (unsigned)value.wgm0_flag);
}

// Give the emitted program the caller's original two-record buffer.
int main(int argc, char **argv) {
	wgr_19pwuaRYPmV7XTUPE_Token data[] = {
		{UINT32_C(2147483648), INT32_MAX, false, UINT8_C(17)},
		{UINT32_C(23), -7, false, UINT8_C(4)},
	};
	const wvrt_mut_slice full = {data, 2, sizeof *data};
	const wgr_19pwuaRYPmV7XTUPE_Token replacement = {UINT32_MAX, INT32_MIN, true, UINT8_MAX};

	// An invalid store must trap before touching inaccessible backing storage.
	if (argc == 2) {
		const wvrt_mut_slice inaccessible = {NULL, full.wvrt_length, sizeof *data};
		if (strcmp(argv[1], "negative") == 0) { (void)wgf_19pwuaRYPmV7XTUPE_replace_token(inaccessible, -1, replacement); }
		if (strcmp(argv[1], "end") == 0) { (void)wgf_19pwuaRYPmV7XTUPE_replace_token(inaccessible, full.wvrt_length, replacement); }
		return 2;
	}

	const wgr_19pwuaRYPmV7XTUPE_Token observed = wgf_19pwuaRYPmV7XTUPE_replace_token(full, 1, replacement);
	printf("%d", wove_emitted_main(argc, argv));
	print_token(observed);
	print_token(data[0]);
	print_token(data[1]);
	putchar('\n');
	return 0;
}
