// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// Shared field instances retain each original backing until its owner retires in reverse declaration order.
static const size_t wove_track_drop_order[] = {1, 0};
#include "../../../../support/array_order_tracking.h"
