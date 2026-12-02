/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_FIXED_PARAMETER_IDENTITY_H
#define WOVE_FIXED_PARAMETER_IDENTITY_H
#include <stdint.h>
/* Shared loans of the same original inline field have the same byte address. */
static inline int32_t fixture_same_bytes(const uint8_t left[42], const uint8_t right[42]) {
    return left == right && left[0] == 0 && left[41] == 0 ? 42 : 1;
}
#endif
