// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// Drop the unselected argument in choose, then the selected result on normal and early returns.
static const unsigned wove_track_drop_order[] = {5, 4, 3, 2, 1, 0, 8, 7, 6, 11, 10, 9};
#include "../../support/array_order_tracking.h"
