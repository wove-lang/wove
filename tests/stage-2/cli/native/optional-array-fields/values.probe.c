// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// Row payload, present-empty bytes, then spare are allocated in order; the taken empty local retires last.
static const size_t wove_track_drop_order[] = {0, 2, 1};
#include "../../../../support/array_order_tracking.h"
