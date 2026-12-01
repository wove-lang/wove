// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// Each differently aligned scalar payload releases exactly its original backing and descriptor.
static const size_t wove_track_drop_order[] = {0, 1, 2, 3, 4, 5};
#include "../../../support/array_order_tracking.h"
