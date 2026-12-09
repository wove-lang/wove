// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// The moved record releases only its own allocation; the caller's borrowed backing survives until its owner ends.
static const size_t wove_track_drop_order[] = {1, 0};
#include "../../../../support/array_order_tracking.h"
