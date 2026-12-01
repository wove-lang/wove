// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// Copyable enum rows leave the one enclosing heap owner to drop exactly once.
static const size_t wove_track_drop_order[] = {0};
#include "../../../../support/array_order_tracking.h"
