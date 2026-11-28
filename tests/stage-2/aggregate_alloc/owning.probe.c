// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// Each replacement retires its old payload. The array and local then clean up in reverse order.
static const size_t wove_track_drop_order[] = {1, 2, 4, 0, 3, 6, 7, 9, 5, 8};
#include "../../support/array_order_tracking.h"
