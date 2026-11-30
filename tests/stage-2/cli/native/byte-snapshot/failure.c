/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */

#include <errno.h>
#include "allocation.h"
#include "failure.h"

/* Supply stable bytes and reject the descriptor or backing allocation on request. */
char *fixture_snapshot_failure(int32_t mode) {
	static char bytes[] = {3, 0};
	fixture_snapshot_arm(mode == 3 ? 0 : mode);
	errno = 19;
	return bytes;
}

/* Observe errno before any later native call replaces it. */
int32_t fixture_snapshot_errno(void) { return errno; }
