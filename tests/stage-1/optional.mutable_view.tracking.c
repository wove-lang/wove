// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// Borrowed optional construction and callee exits must leave both original owners for caller cleanup.
static const unsigned wove_track_drop_order[] = {1, 0};
#include "../support/array_order_tracking.h"
