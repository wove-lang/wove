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
} wgr_Mt0eQ508YYyIvzeVmvMHda6H2XzIeOYwu2E8Gsqp3KrRDrN0000000673747275637400000005546f6b656eE;

#undef main
int wove_emitted_main(int argc, char **argv);
wgr_Mt0eQ508YYyIvzeVmvMHda6H2XzIeOYwu2E8Gsqp3KrRDrN0000000673747275637400000005546f6b656eE wgf_Mt0eQ508YYyIvzeVmvMHda6H2XzIeOYwu2E8Gsqp3KrRDfN00000002666e0000000d666f72776172645f746f6b656eE(wvrt_slice view, int32_t index);
int32_t wgf_Mt0eQ508YYyIvzeVmvMHda6H2XzIeOYwu2E8Gsqp3KrRDfN00000002666e0000000b746f6b656e5f636f756e74E(wvrt_slice view);

// Pass typed C storage to the emitted slice readers and observe the copies.
int main(int argc, char **argv) {
	wgr_Mt0eQ508YYyIvzeVmvMHda6H2XzIeOYwu2E8Gsqp3KrRDrN0000000673747275637400000005546f6b656eE data[] = {
		{UINT32_MAX, INT32_MIN, true, UINT8_MAX},
		{UINT32_C(2147483648), INT32_MAX, false, UINT8_C(17)},
	};
	const wvrt_slice full = {data, 2, sizeof *data};
	const wvrt_slice empty = {NULL, 0, sizeof *data};

	// An invalid index must trap even when the backing storage is inaccessible.
	if (argc == 2) {
		const wvrt_slice inaccessible = {NULL, full.wvrt_length, sizeof *data};
		if (strcmp(argv[1], "negative") == 0) { (void)wgf_Mt0eQ508YYyIvzeVmvMHda6H2XzIeOYwu2E8Gsqp3KrRDfN00000002666e0000000d666f72776172645f746f6b656eE(inaccessible, -1); }
		if (strcmp(argv[1], "end") == 0) { (void)wgf_Mt0eQ508YYyIvzeVmvMHda6H2XzIeOYwu2E8Gsqp3KrRDfN00000002666e0000000d666f72776172645f746f6b656eE(inaccessible, full.wvrt_length); }
		return 2;
	}

	const wgr_Mt0eQ508YYyIvzeVmvMHda6H2XzIeOYwu2E8Gsqp3KrRDrN0000000673747275637400000005546f6b656eE first = wgf_Mt0eQ508YYyIvzeVmvMHda6H2XzIeOYwu2E8Gsqp3KrRDfN00000002666e0000000d666f72776172645f746f6b656eE(full, 0);
	const wgr_Mt0eQ508YYyIvzeVmvMHda6H2XzIeOYwu2E8Gsqp3KrRDrN0000000673747275637400000005546f6b656eE second = wgf_Mt0eQ508YYyIvzeVmvMHda6H2XzIeOYwu2E8Gsqp3KrRDfN00000002666e0000000d666f72776172645f746f6b656eE(full, 1);
	data[0] = second;
	const wgr_Mt0eQ508YYyIvzeVmvMHda6H2XzIeOYwu2E8Gsqp3KrRDrN0000000673747275637400000005546f6b656eE updated = wgf_Mt0eQ508YYyIvzeVmvMHda6H2XzIeOYwu2E8Gsqp3KrRDfN00000002666e0000000d666f72776172645f746f6b656eE(full, 0);
	printf("%d %" PRId32 " %" PRId32 " %" PRIu32 " %" PRId32 " %d %u %" PRIu32 " %" PRId32 " %d %u %" PRIu32 "\n",
		wove_emitted_main(argc, argv), wgf_Mt0eQ508YYyIvzeVmvMHda6H2XzIeOYwu2E8Gsqp3KrRDfN00000002666e0000000b746f6b656e5f636f756e74E(full), wgf_Mt0eQ508YYyIvzeVmvMHda6H2XzIeOYwu2E8Gsqp3KrRDfN00000002666e0000000b746f6b656e5f636f756e74E(empty),
		first.wgm0_kind, first.wgm0_start, first.wgm0_ready, (unsigned)first.wgm0_flag,
		second.wgm0_kind, second.wgm0_start, second.wgm0_ready, (unsigned)second.wgm0_flag, updated.wgm0_kind);
	return 0;
}
