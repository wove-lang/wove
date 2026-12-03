// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// Match every original allocation and its language-defined cleanup order exactly once.
static const size_t wove_track_drop_order[] = {1, 3, 2, 0};
#include "../../../../support/array_order_tracking.h"
