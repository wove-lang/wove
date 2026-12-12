// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// The final recovered binding drops its payload before the earlier input binding in each function.
static const size_t wove_track_drop_order[] = {1, 0, 2, 3};
#include "../../../../support/array_order_tracking.h"
