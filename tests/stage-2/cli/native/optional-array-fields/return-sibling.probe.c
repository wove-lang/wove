// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// The callee retires the sibling before its caller receives and later drops the selected field.
static const size_t wove_track_drop_order[] = {0, 1};
#include "../../../../support/array_order_tracking.h"
