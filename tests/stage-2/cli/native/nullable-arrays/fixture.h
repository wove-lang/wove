// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_NULLABLE_ARRAY_FIXTURE_H
#define WOVE_NULLABLE_ARRAY_FIXTURE_H
#include <stdint.h>
#include <stdio.h>
#include "counts.h"
static uint32_t fixture_trace;
// Record each evaluated scalar operand in source order.
static inline int64_t fixture_mark(int64_t value) { fixture_trace = fixture_trace * 10 + (uint32_t)value; return value; }
// Expose the native call's ordered effects without inspecting emitted C.
static inline uint32_t fixture_observed(void) { return fixture_trace; }
// Observe the original signed count even when the data argument is absent.
static inline int32_t fixture_read(const int32_t *data, int64_t count, int32_t token) {
    fixture_trace = fixture_trace * 10 + 9;
    return (data ? data[0] : 100) + (int32_t)count + token;
}
// Mutate only the first element and retain the original native null behavior.
static inline int32_t fixture_write(int32_t *data, int32_t token) {
    if (!data) { return -1; }
    data[0] = token;
    return data[1];
}
// A selected native constant supplies the present view's minimum capacity.
static inline int32_t fixture_constant(const int32_t *data) { return data ? data[1] : -2; }
// Read zero elements when the original formal count is zero.
static inline int32_t fixture_precedence(const int32_t *data, uint32_t count) { return data && count ? data[0] : -3; }
// The count slot is always present, including when the data pointer is absent.
static inline int32_t fixture_inout(int32_t *data, uint32_t *count) {
    uint32_t original = *count;
    *count = 1;
    return data ? data[0] : (int32_t)original;
}
// Permit repeated shared loans and give no invented storage to absent operands.
static inline int32_t fixture_pair(const int32_t *left, const int32_t *right) { return (left ? left[0] : 10) + (right ? right[0] : 20); }
// Supply an exclusive pair only after Wove proves its ordinary loan rules.
static inline int32_t fixture_exclusive(int32_t *left, int32_t *right) { return (left ? left[0] : 10) + (right ? right[0] : 20); }
// Preserve the separate mutable C-string contract boundary.
static inline int32_t fixture_mutable_string(char *data) { return data ? 1 : 0; }
// A short present view must trap before this observable native effect.
static inline int32_t fixture_unreachable(const int32_t *data) { puts("unexpected native entry"); return data ? 0 : 1; }
#endif
