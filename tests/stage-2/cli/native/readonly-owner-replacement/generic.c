// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// Verify old, incoming and detached allocation identities are each released once.
static const unsigned wove_track_drop_order[] = {2, 3, 1, 0, 6, 7, 5, 4};
#include "../../../../support/array_order_tracking.h"
