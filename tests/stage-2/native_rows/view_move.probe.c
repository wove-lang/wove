// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// A rejected branch drops its local. Each replacement releases the old row.
// Finally the numeric row and container precede the byte row and container.
static const size_t wove_track_drop_order[] = {2, 1, 3, 6, 5, 4, 0};
#include "../../support/array_order_tracking.h"
