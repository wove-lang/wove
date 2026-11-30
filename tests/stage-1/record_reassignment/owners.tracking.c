// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// Retire old records after each replacement, then moved and refilled bindings on exit.
static const unsigned wove_track_drop_order[] = {
	2, 1, 0, 5, 4, 3,
	8, 7, 6, 11, 10, 9, 14, 13, 12,
	17, 16, 15, 20, 19, 18
};
#include "../../support/array_order_tracking.h"
