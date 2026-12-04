// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// Require exact original descriptor/backing release in the established concrete cleanup order.
static const size_t wove_track_drop_order[] = {1, 0, 2};
#include "../../../../support/array_order_tracking.h"
