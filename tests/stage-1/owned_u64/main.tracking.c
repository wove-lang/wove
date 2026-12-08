// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <stdint.h>
#include <stddef.h>

static const size_t wove_track_drop_order[] = {1, 0};
#define tracked_calloc ledger_calloc
#include "../../support/array_order_tracking.h"
#undef tracked_calloc

// Match each fixture-owned backing to its declared 64-bit element representation.
void *tracked_calloc(size_t count, size_t size) {
	size_t expected = backings == 0 ? 1 : 2;
	if (count != expected || size != sizeof(uint64_t)) { fail("unexpected u64 array storage"); }
	return ledger_calloc(count, size);
}
