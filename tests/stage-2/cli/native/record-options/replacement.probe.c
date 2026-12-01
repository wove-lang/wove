// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>
#include "ledger.h"

// Assert exact allocation identity and destruction order independently of the emitted program.
static const size_t wove_track_drop_order[] = {0, 1, 2, 3};
#include "../../../../support/array_order_tracking.h"
static int32_t observed_sequence = -1;

// The RHS observes the previous payload before replacement drops it, and each event occurs once.
void optional_expect_state(int32_t expected_drops, int32_t sequence) {
	if (dropped != (size_t)expected_drops || sequence != ++observed_sequence) {
		fail("record option replacement evaluation or destruction order changed");
	}
}
