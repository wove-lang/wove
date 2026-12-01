// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// Case locals finish before a successor local, and early returns drop inner storage first.
static const unsigned wove_track_drop_order[] = {1, 2, 0, 4, 3, 5};
#include "../../support/array_order_tracking.h"
