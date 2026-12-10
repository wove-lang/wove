// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_OWNED_FACTORY_LENDERS_H
#define WOVE_OWNED_FACTORY_LENDERS_H
#include <stdint.h>
#include <string.h>
// Observe the pointer into the actual returned byte owner and its live element.
static inline int32_t fixture_cursor_at(char *cursor, const uint8_t *input, uint32_t length, uint32_t offset) {
    return offset < length && cursor == (char *)input + offset && *cursor == (char)input[offset] ? 42 : 1;
}
// A distinct native element type protects generic owned-result completion from byte-only handling.
static inline const uint32_t *fixture_words(const uint32_t *input) { return input + 1; }
// Observe the same actual returned word allocation without deriving a Wove offset from pointer bits.
static inline int32_t fixture_word_at(const uint32_t *cursor, const uint32_t *input) {
    return cursor == input + 1 && *cursor == 42 ? 42 : 1;
}
#endif
