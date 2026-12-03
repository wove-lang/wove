// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// The returned replacement drops first; array rows retain their original forward indices.
static const size_t wove_track_drop_order[] = {8, 7, 2, 1, 4, 3, 6, 5, 0};
#include "../../../../support/array_order_tracking.h"
