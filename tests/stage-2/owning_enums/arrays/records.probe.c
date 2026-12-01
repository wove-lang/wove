// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// Array element destructors retire the two nested Box owners before each enclosing descriptor.
static const size_t wove_track_drop_order[] = {2, 1, 0, 5, 4, 3, 7, 8, 6};
#include "../../../support/array_order_tracking.h"
