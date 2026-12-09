// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <stdint.h>
// Observe the actual end pointer while producing no native alias value.
static inline int32_t fixture_cross_at(char *cursor, const uint8_t *input, uint32_t length) {
    return length == 4 && cursor == (char *)input + 2 && *cursor == 'x' ? 42 : 1;
}
