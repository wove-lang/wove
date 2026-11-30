// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>
#include "ledger.h"

// Replacement retires the old field only after its RHS, then final cleanup drops siblings in reverse order.
static const size_t wove_track_drop_order[] = {0, 2, 3, 1, 4};
#include "../../../../support/array_order_tracking.h"
static int32_t observed_sequence;

// Calls from the RHS observe the old owner before its drop and must execute exactly once.
void optional_expect_state(int32_t expected_drops, int32_t sequence) {
	if (dropped != (size_t)expected_drops || sequence != ++observed_sequence) {
		fail("replacement evaluation or destruction order changed");
	}
}
