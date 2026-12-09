// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// Only the original owned allocations drop; copied readonly components retain independent backing.
static const size_t wove_track_drop_order[] = {2, 3, 1, 0};
#include "../../../../support/array_order_tracking.h"
