// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// Require the original descriptor and backing identities in exact recursive cleanup order.
static const size_t wove_track_drop_order[] = {1, 2, 3, 0};
#include "../../../../support/array_order_tracking.h"
