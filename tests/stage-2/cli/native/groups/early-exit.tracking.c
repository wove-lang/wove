// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// Each iteration retires its grouped owner; the terminal iteration also retires the outer guard.
static const unsigned wove_track_drop_order[] = {1, 2, 0};
#include "../../../../support/array_order_tracking.h"
