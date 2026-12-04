// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// The field survives its parent transfer and is released exactly once.
static const size_t wove_track_drop_order[] = {1, 0};
#include "../../../../support/array_order_tracking.h"
