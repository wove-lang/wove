// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// The callee transfers the original payload through the result, leaving the caller's guard live.
static const unsigned wove_track_drop_order[] = {1, 0};
#include "../../support/array_order_tracking.h"
