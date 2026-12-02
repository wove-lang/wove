// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// Even an empty transferred byte owner keeps its original descriptor and backing until result cleanup.
static const unsigned wove_track_drop_order[] = {1, 0};
#include "../../support/array_order_tracking.h"
