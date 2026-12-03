/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <stdbool.h>
#include <stdint.h>

/* Independent loans must retain one static field and distinguish another table. */
static inline bool fixture_same_backing(const uint64_t left[2], const uint64_t right[2], const uint64_t other[2]) {
    return left == right && left != other && left[0] == 17 && left[1] == 42;
}
