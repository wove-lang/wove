// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_SCOPED_NATIVE_OUTPUTS_H
#define WOVE_SCOPED_NATIVE_OUTPUTS_H
#include <stddef.h>
#include <stdint.h>
typedef char *fixture_cursor;
static int32_t fixture_writes;
static int32_t fixture_evaluations;
// Produce the actual original native pointer, with no copied storage.
static inline fixture_cursor fixture_first(const char *input) { return (char *)input; }
// Supply an equivalent unmarked control for rejection of capability laundering.
static inline fixture_cursor fixture_raw(const char *input) { return (char *)input; }
// Supply a distinct marked nominal control sharing the same native ABI.
static inline fixture_cursor fixture_other(const char *input) { return (char *)input; }
// Count evaluation of an ordinary Wove lender helper.
static inline int32_t fixture_tick(void) { return ++fixture_evaluations; }
// Every admitted normal return writes the actual input's interior alias when present.
static inline int32_t fixture_write(const char *input, fixture_cursor *out) {
    ++fixture_writes;
    if (out != NULL) { *out = (char *)input + 1; }
    return 42;
}
// Required destinations share the exact pointer-to-native-value ABI.
static inline int32_t fixture_required(const char *input, fixture_cursor *out) { return fixture_write(input, out); }
// Original byte-view preparation preserves the caller's backing address.
static inline int32_t fixture_bytes(const uint8_t *input, uint32_t length, fixture_cursor *out) {
    (void)length;
    return fixture_write((const char *)input, out);
}
// Original array-view preparation retains the exact caller address and count.
static inline int32_t fixture_array(const uint8_t *input, uint32_t length, fixture_cursor *out) { return fixture_bytes(input, length, out); }
// A marked by-value input retains its original lender while publishing exact native bits.
static inline int32_t fixture_scoped(fixture_cursor input, fixture_cursor *out) { return fixture_write(input, out); }
// Independent required outputs let the checker prove actual destination exclusivity.
static inline int32_t fixture_two(const char *input, fixture_cursor *one, fixture_cursor *two) {
    *one = (char *)input;
    *two = (char *)input + 1;
    return 42;
}
// Output-first order exposes a later attempted read of an exclusively leased slot.
static inline int32_t fixture_order(fixture_cursor *out, fixture_cursor input) { return fixture_scoped(input, out); }
// Native address and pointee observations prove old copies and current outputs independently.
static inline int32_t fixture_at(fixture_cursor cursor, const uint8_t *input, uint32_t length, uint32_t offset) {
    return offset < length && cursor == (char *)input + offset && *cursor == (char)input[offset] ? 42 : 1;
}
// Check actual present/absent calls and single source evaluation without inspecting generated C.
static inline int32_t fixture_counts(int32_t writes, int32_t evaluations) {
    return fixture_writes == writes && fixture_evaluations == evaluations ? 42 : 1;
}
#endif
