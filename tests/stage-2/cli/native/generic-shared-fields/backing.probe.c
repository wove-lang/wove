// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// Shared field copies and returned descriptors retire without freeing their borrowed backing.
static const size_t wove_track_drop_order[] = {0};
#include "../../../../support/array_order_tracking.h"
