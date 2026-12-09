// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_SCOPED_NATIVE_VALUES_H
#define WOVE_SCOPED_NATIVE_VALUES_H
#include <stddef.h>
#include <stdint.h>
typedef const uint8_t *fixture_cursor;
// Return the actual caller's original interior address without allocating.
static inline fixture_cursor fixture_interior(const char *input) { return (const uint8_t *)input + 1; }
// Forward the exact native value, including its original address.
static inline fixture_cursor fixture_relay(fixture_cursor cursor) { return cursor; }
// A null bit pattern does not cancel the authored conservative lender contract.
static inline fixture_cursor fixture_null(const uint8_t *input, uint32_t extent) { (void)input; (void)extent; return NULL; }
// Prove address identity and native readability while the actual backing remains live.
static inline int32_t fixture_matches(fixture_cursor cursor, const uint8_t *input, uint32_t extent) {
    return extent >= 2 && cursor == input + 1 && *cursor == 42 ? 42 : 1;
}
// Check the null bits without assigning ownership or dereference rights in Wove.
static inline int32_t fixture_is_null(fixture_cursor cursor) { return cursor == NULL ? 42 : 2; }
#endif
