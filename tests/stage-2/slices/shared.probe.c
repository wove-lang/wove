// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include "wove_runtime.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#undef main
int wove_emitted_main(int argc, char **argv);
uint8_t wgf_MwO7S30zPE2jjBDJ6jEvRLaiZWdTqCP4V4nvAzwGSogdDfN00000002666e0000000c666f72776172645f72656164E(wvrt_slice view, int32_t index);
int32_t wgf_MwO7S30zPE2jjBDJ6jEvRLaiZWdTqCP4V4nvAzwGSogdDfN00000002666e0000000e666f72776172645f6c656e677468E(wvrt_slice view);
_Bool wgf_MwO7S30zPE2jjBDJ6jEvRLaiZWdTqCP4V4nvAzwGSogdDfN00000002666e0000000d6861735f6c6173745f62797465E(wvrt_slice view, uint8_t value);

// Supply native slice descriptors to the emitted functions and their reborrows.
int main(int argc, char **argv) {
	const uint8_t data[] = {7, 9, UINT8_MAX};
	const wvrt_slice full = {data, 3, sizeof *data};
	const wvrt_slice empty = {NULL, 0, sizeof *data};
	// Each requested out-of-bounds read must terminate in the Wove runtime.
	if (argc == 2) {
		if (strcmp(argv[1], "negative") == 0) { (void)wgf_MwO7S30zPE2jjBDJ6jEvRLaiZWdTqCP4V4nvAzwGSogdDfN00000002666e0000000c666f72776172645f72656164E(full, -1); }
		if (strcmp(argv[1], "end") == 0) { (void)wgf_MwO7S30zPE2jjBDJ6jEvRLaiZWdTqCP4V4nvAzwGSogdDfN00000002666e0000000c666f72776172645f72656164E(full, full.wvrt_length); }
		if (strcmp(argv[1], "empty") == 0) { (void)wgf_MwO7S30zPE2jjBDJ6jEvRLaiZWdTqCP4V4nvAzwGSogdDfN00000002666e0000000c666f72776172645f72656164E(empty, 0); }
		return 2;
	}
	printf("%d %u %" PRId32 " %" PRId32 " %d %d\n", wove_emitted_main(argc, argv),
		(unsigned)wgf_MwO7S30zPE2jjBDJ6jEvRLaiZWdTqCP4V4nvAzwGSogdDfN00000002666e0000000c666f72776172645f72656164E(full, 2),
		wgf_MwO7S30zPE2jjBDJ6jEvRLaiZWdTqCP4V4nvAzwGSogdDfN00000002666e0000000e666f72776172645f6c656e677468E(full), wgf_MwO7S30zPE2jjBDJ6jEvRLaiZWdTqCP4V4nvAzwGSogdDfN00000002666e0000000e666f72776172645f6c656e677468E(empty),
		wgf_MwO7S30zPE2jjBDJ6jEvRLaiZWdTqCP4V4nvAzwGSogdDfN00000002666e0000000d6861735f6c6173745f62797465E(full, UINT8_MAX), wgf_MwO7S30zPE2jjBDJ6jEvRLaiZWdTqCP4V4nvAzwGSogdDfN00000002666e0000000d6861735f6c6173745f62797465E(empty, UINT8_MAX));
	return 0;
}
