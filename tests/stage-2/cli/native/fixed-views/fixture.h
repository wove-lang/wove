/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include <stdint.h>
typedef uint16_t fixture_word;
/* Compare simultaneous live scalar loans and their native values. */
static inline int32_t scalar_same(const uint32_t *a, const uint32_t *b) {
 return a == b && a[0] == 42 ? 42 : 1;
}
/* A native alias retains its native stride and original local address. */
static inline int32_t native_same(const fixture_word *a, const fixture_word *b) {
 return a == b && a[0] == 42 ? 42 : 1;
}
