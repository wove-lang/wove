// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// Early return drops the old middle row, then the still-initialized array in original slot order.
static const size_t wove_track_drop_order[] = {4, 3, 2, 1, 8, 7, 6, 5, 0};
#include "../../../../support/array_order_tracking.h"
