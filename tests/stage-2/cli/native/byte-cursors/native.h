/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_BYTE_CURSOR_NATIVE_H
#define WOVE_BYTE_CURSOR_NATIVE_H
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

static uint32_t fixture_calls;
/* Observe original addresses without producing a pointer or dereferencing a boundary. */
static inline bool fixture_original(const unsigned char *cursor, const unsigned char *source,
 uint32_t length, uint32_t position) {
 if (position > length) return false;
 return cursor == (position == 0 ? source : source + position);
}
/* Observe the distinct authored native char category at its original boundary. */
static inline bool fixture_char_original(const char *cursor, const char *source, uint32_t position) {
 return cursor == (position == 0 ? source : source + position);
}
/* Supply a native char value while retaining the authored element identity. */
static inline char fixture_char_value(uint8_t value) { return (char)value; }
/* Record once-only index evaluation. */
static inline uint32_t fixture_index(void) { ++fixture_calls; return 2; }
/* Observe the number of index evaluations after the constructed pointer is captured. */
static inline uint32_t fixture_count(void) { return fixture_calls; }
/* An invalid constructor must trap before this observable native consumer. */
static inline int32_t fixture_forbidden(const unsigned char *cursor) {
 (void)cursor;
 puts("entered forbidden cursor consumer");
 return 99;
}
/* Consume the cursor without retaining it beyond the native call. */
static inline bool fixture_present(const unsigned char *cursor) { return cursor != NULL; }
/* Read one fixture-owned initialized byte through the original cursor. */
static inline uint8_t fixture_byte(const unsigned char *cursor) { return *cursor; }
#endif
