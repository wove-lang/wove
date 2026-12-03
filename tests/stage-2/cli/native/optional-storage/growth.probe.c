// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// One outer backing grows while every absent and present element retains its initialized state.
#define WOVE_TRACK_GROWN_ARRAY 0
#define WOVE_TRACK_GROWN_CAPACITY 4
static const size_t wove_track_drop_order[] = {2, 1, 0};
#include "../../../../support/array_order_tracking.h"
