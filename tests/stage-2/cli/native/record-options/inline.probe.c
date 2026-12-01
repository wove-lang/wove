// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// The present inline payload remains the sole allocation and is dropped exactly once.
static const size_t wove_track_drop_order[] = {0};
#include "../../../../support/array_order_tracking.h"
