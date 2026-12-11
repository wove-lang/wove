// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// Every original active payload and remaining owner drops its backing and descriptor once.
static const size_t wove_track_drop_order[] = {1, 0, 2};
#include "../../../../support/array_order_tracking.h"
