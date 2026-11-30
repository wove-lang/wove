// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_SEED_RESERVE_PROBE_H
#define WOVE_SEED_RESERVE_PROBE_H
#include "faults.h"
#include <stdbool.h>
#include <errno.h>

static bool reject_allocation;
// The payload outlives failed growth and is released before its containing record array.
static const unsigned wove_track_drop_order[] = {1, 0};
#define tracked_calloc reserve_ledger_calloc
#include "../../support/array_order_tracking.h"
#undef tracked_calloc

// Leave the fault armed through capacity requests that need no new allocation.
void reject_next_allocation(void) {
	// An unconsumed request would conceal an earlier missing allocation attempt.
	if (reject_allocation) { fail("unconsumed allocation fault"); }
	reject_allocation = true;
}

// Fail one backing allocation before asking the existing ledger to record any new storage.
void *tracked_calloc(size_t count, size_t size) {
	// The failed growth must leave the ledger's original backing and payload live.
	if (reject_allocation) {
		reject_allocation = false;
		errno = ENOMEM;
		return NULL;
	}
	return reserve_ledger_calloc(count, size);
}
#endif
