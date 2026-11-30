// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// Growing the array retains its old payloads; the fourth append uses spare capacity.
static const unsigned wove_track_drop_order[] = {1, 2, 3, 4, 0};
#define WOVE_TRACK_GROWN_ARRAY 0
#define WOVE_TRACK_GROWN_CAPACITY 4
#include "../../support/array_order_tracking.h"
