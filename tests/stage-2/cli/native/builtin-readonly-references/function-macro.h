/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_FUNCTION_MACRO_H
#define WOVE_FUNCTION_MACRO_H
#include <stdint.h>
#include <stddef.h>
typedef uintptr_t Address;
/* Observe the descriptor's original physical backing through each owner transfer. */
static inline Address fixture_data_address(const uint8_t *bytes, size_t count) {
    return count == 1 ? (uintptr_t)bytes : 0;
}
/* The actual function and same-named macro deliberately have different results. */
static inline int32_t fixture_choose(int32_t value) { return value + 1; }
#define fixture_choose(value) ((value) + 101)
/* Adapted array calls must select the actual function too. */
static inline int32_t fixture_sum(const int32_t *values, size_t count) {
    return count == 1 ? values[0] + 1 : -1;
}
#define fixture_sum(values, count) ((count) == 1 ? (values)[0] + 101 : -1)
#endif
