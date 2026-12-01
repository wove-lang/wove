// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

// Extraction preserves row identities; truncation and the unextracted enum each release their exact children.
static const size_t wove_track_drop_order[] = {2, 1, 0, 4, 5, 3};
#include "../../../support/array_order_tracking.h"
