// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// Returned old variants drop first; the retained fixed value and heap owners follow once.
static const size_t wove_track_drop_order[] = {1, 3, 4, 2, 0};
#include "../../../../support/array_order_tracking.h"
