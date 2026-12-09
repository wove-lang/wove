// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// Both concrete retained arrays drop before either independently borrowed native-width backing.
static const size_t wove_track_drop_order[] = {3, 2, 1, 0};
#include "../../../../support/array_order_tracking.h"
