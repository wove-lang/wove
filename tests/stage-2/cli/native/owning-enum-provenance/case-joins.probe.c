// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// Both actual branch acquisitions and the unit/payload join retain their original backing and exact cleanup.
static const size_t wove_track_drop_order[] = {1, 0, 2, 3, 4};
#include "../../../../support/array_order_tracking.h"
