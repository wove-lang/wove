/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#include <stdint.h>

static int32_t state;

/* Write unsynchronized native state to exercise admission without execution. */
static inline int32_t change(int32_t value) { return state = value; }
