// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// Clearing the present field drops its first allocation; taking and unwrapping transfers the replacement until normal cleanup.
static const size_t wove_track_drop_order[] = {0, 1};
#include "../../../../support/array_order_tracking.h"
