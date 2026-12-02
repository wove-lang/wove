// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// Growing the scalar byte field retires its prior backing before dropping the owner descriptor.
static const unsigned wove_track_drop_order[] = {0};
#define WOVE_TRACK_GROWN_ARRAY 0
#define WOVE_TRACK_GROWN_CAPACITY 2
#include "../../support/array_order_tracking.h"
