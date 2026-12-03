// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// Require every original descriptor and backing to be released once in language cleanup order.
static const size_t wove_track_drop_order[] = {1, 2, 0};
#include "../../../../support/array_order_tracking.h"
