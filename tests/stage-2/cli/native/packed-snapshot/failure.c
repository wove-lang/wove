/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */

#include "allocation.h"
#include "failure.h"
#include <errno.h>
#include <stddef.h>
#include <stdint.h>

/* Arm each table/row allocation boundary, including empty rows, after C supplies its backing. */
char *fixture_snapshot_failure(int32_t mode, int32_t count, int32_t bound) {
	static char bytes[] = {'a', 0, 0, (char)0xff, 'b', 0};
	(void)count; (void)bound;
	int32_t failure = mode <= 8 ? mode : 0;
	if (mode == 10 || mode == 11 || mode == 13 || mode == 15) { failure = 1; }
	if (mode == 12) { failure = 2; }
	fixture_snapshot_arm(failure);
	errno = 19;
	if (mode == 13) { return NULL; }
	if (mode >= 14) { return (char *)(uintptr_t)1; }
	return bytes;
}

/* Successful snapshot construction restores the producer's errno despite allocator changes. */
int32_t fixture_snapshot_errno(void) { return errno; }
