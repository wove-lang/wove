// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// Each nested holder drops fields in reverse declaration order, on both ordinary and early exit.
static const size_t wove_track_drop_order[] = {3, 2, 1, 0, 7, 6, 5, 4};
#include "../../../../support/array_order_tracking.h"
