// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// Each unselected or unmoved parameter dies in the callee; selected results and caller guards follow.
static const unsigned wove_track_drop_order[] = {1, 0, 2, 3, 5, 4, 7, 6, 8};
#include "../../support/array_order_tracking.h"
