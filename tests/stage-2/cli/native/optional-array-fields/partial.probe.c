// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// Taken locals retire first; partially moved holders still drop each live Row array exactly once.
static const size_t wove_track_drop_order[] = {0, 1, 2, 3};
#include "../../../../support/array_order_tracking.h"
