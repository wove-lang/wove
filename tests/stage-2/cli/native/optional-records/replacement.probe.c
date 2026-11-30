// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// Assert exact allocation identity and destruction order independently of the emitted program.
static const size_t wove_track_drop_order[] = {0, 1, 2, 3};
#include "../../../../support/array_order_tracking.h"
