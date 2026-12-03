// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// Check original allocation identity and reverse scope cleanup, including consumed slots.
static const size_t wove_track_drop_order[] = {4, 3, 1, 2, 0};
#include "../../../../support/array_order_tracking.h"
