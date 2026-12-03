// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_OWNED_FIELD_ORDER_H
#define WOVE_OWNED_FIELD_ORDER_H
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
static uint32_t steps;

// Observe the index once before the value, including on the trapping path.
static inline uint32_t fixture_index(void) {
    if (++steps != 1) { abort(); }
    (void)fputc('I', stdout);
    (void)fflush(stdout);
    return 0;
}

// A second evaluation or a value-before-index order fails immediately.
static inline uint32_t fixture_value(void) {
    if (++steps != 2) { abort(); }
    (void)fputc('V', stdout);
    (void)fflush(stdout);
    return 42;
}

// Check the complete operation without changing its observation.
static inline uint32_t fixture_count(void) { return steps; }
#endif
