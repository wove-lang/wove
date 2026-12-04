// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// Retire the source container before independent backing; the copied descriptor retains only its original bytes.
static const unsigned wove_track_drop_order[] = {2, 1, 0};
#include "../../../../support/array_order_tracking.h"
