// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <stddef.h>
#include <stdint.h>
// A named reference acquires neither an allocation nor an owned cleanup slot.
static const size_t wove_track_drop_order[] = {0};
#include "../../../../support/array_order_tracking.h"
// The borrowed bytes must still point at the owner's original live allocation.
int32_t fixture_original_bytes(const uint8_t input[42]) {
    return input == live[0].backing && input[0] == 0 && input[41] == 0 ? 42 : 1;
}
