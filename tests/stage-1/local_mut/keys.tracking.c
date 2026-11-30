// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// Replacement retires the old key; owner cleanup later retires both remaining slots and the array.
static const unsigned wove_track_drop_order[] = {
	10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 15, 14, 13, 12, 11, 0,
	26, 25, 24, 23, 22, 21, 20, 19, 18, 17, 31, 30, 29, 28, 27, 16
};
#include "../../support/array_order_tracking.h"
