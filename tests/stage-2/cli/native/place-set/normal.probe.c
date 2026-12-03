// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// Single-argv entry borrows one stack row; these are only the program-owned arrays.
// Replacements allocate before retiring the prior owner, then lexical cleanup releases the survivors.
static const size_t wove_track_drop_order[] = {1, 2, 3, 4, 0};
#include "../../../../support/array_order_tracking.h"
