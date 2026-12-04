// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// Retire each old field after its RHS, preserve the detached member and sibling,
// and release the final holder's recursive payload exactly once.
static const unsigned wove_track_drop_order[] = {3, 2, 4, 5, 1, 7, 6, 0};
#include "../../support/array_order_tracking.h"
