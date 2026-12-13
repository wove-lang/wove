// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_CURSOR_LENDER_H
#define WOVE_CURSOR_LENDER_H
#include <stdbool.h>
#include <stdint.h>
typedef uint32_t lender_word;
// Write exactly the original caller-selected native element prefix.
static inline void lender_store(lender_word *destination, uint32_t count) {
 // The caller supplies the initialized writable interval; guards lie outside it.
 for (uint32_t i = 0; i < count; ++i) destination[i] = 41 + i;
}
// Check the actual original byte address without returning or manufacturing a pointer.
static inline bool lender_byte_original(const unsigned char *cursor, const unsigned char *source, uint32_t count, uint32_t index) {
 return index <= count && cursor == (index == 0 ? source : source + index);
}
// Check the actual original typed element address and inclusive boundary.
static inline bool lender_word_original(const lender_word *cursor, const lender_word *source, uint32_t count, uint32_t index) {
 return index <= count && cursor == (index == 0 ? source : source + index);
}
// Observe only the caller's initialized selected byte through its actual cursor.
static inline uint8_t lender_byte_read(const unsigned char *cursor) { return *cursor; }
// Observe only the caller's initialized selected native element through its actual cursor.
static inline lender_word lender_word_read(const lender_word *cursor) { return *cursor; }
#endif
