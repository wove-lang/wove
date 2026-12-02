// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <stddef.h>
#include <stdint.h>
// Every original child backing and descriptor drops before its parent, exactly once.
static const size_t wove_track_drop_order[] = {1, 0};
#include "../../../../support/array_order_tracking.h"
// Compare a live shared byte loan against its original allocator-owned backing.
int32_t fixture_original_bytes(const uint8_t input[42]) {
    return input == live[1].backing && input[0] == 0 && input[41] == 0 ? 42 : 1;
}
