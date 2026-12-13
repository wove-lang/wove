// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include "inout.h"
static uint32_t inout_calls, inout_writes;
// Initialize a genuine shared cursor at the caller's original bounded input.
inout_cursor inout_first(const uint8_t *input, uint32_t count) { (void)count; return input; }
// A distinct native factory protects canonical nominal identity without a cast.
inout_cursor inout_other(const uint8_t *input, uint32_t count) { (void)count; return input; }
// An unmarked alias is a rejection control, never a scoped initialization route.
inout_cursor inout_raw(const uint8_t *input, uint32_t count) { (void)count; return input; }
// Read and advance the actual initialized slot, preserving it on the defined error path.
int32_t inout_step(inout_cursor *cursor) {
    ++inout_calls;
    if (!cursor) return 71;
    if (!*cursor) return 72;
    if (**cursor == UINT8_MAX) { errno = EILSEQ; return -1; }
    ++inout_writes;
    if (**cursor == 0) { *cursor = NULL; return 42; }
    ++*cursor;
    return 42;
}
// Write the supplied slot on every present normal return, including stored-null and errors.
int32_t inout_always(inout_cursor *cursor) {
    ++inout_calls;
    if (!cursor) return 71;
    inout_cursor next = *cursor;
    int32_t result = 42;
    if (!next) result = 72;
    else if (*next == UINT8_MAX) { errno = EILSEQ; result = -1; }
    else if (*next == 0) next = NULL;
    else ++next;
    *cursor = next;
    ++inout_writes;
    return result;
}
// A second operand exposes actual evaluation and lease ordering without a hidden source argument.
int32_t inout_after(inout_cursor *cursor, int32_t later) { (void)later; return inout_step(cursor); }
// Two original slots expose overlap independently of their equal native representation.
int32_t inout_pair(inout_cursor *left, inout_cursor *right) { return inout_step(left) + inout_step(right); }
// Existing separate-input publication stays a distinct native contract.
int32_t inout_publish(const uint8_t *input, uint32_t count, inout_cursor *out) {
    (void)count;
    if (out) *out = input;
    return 42;
}
// Observe original address and bytes; the in/out operation itself never receives this separate input.
bool inout_at(inout_cursor cursor, const uint8_t *input, uint32_t count, uint32_t index) {
    return index < count && cursor == input + index && *cursor == input[index];
}
// Native reads make a later use of the exclusively leased slot observable.
int32_t inout_read(inout_cursor cursor) { return cursor ? *cursor : 0; }
// Observe native operation/write counts, including no-write errors and null slot absence.
bool inout_counts(uint32_t calls, uint32_t writes) { return inout_calls == calls && inout_writes == writes; }
// Keep scenario counters independent within one native execution.
void inout_reset(void) { inout_calls = inout_writes = 0; }
// Compare actual original native slot semantics independently of Wove lifetime publication.
bool inout_native_control(void) {
    uint8_t input[] = {11, 42, 0};
    inout_cursor cursor = inout_first(input, 3), old = cursor;
    inout_reset();
    if (inout_step(&cursor) != 42 || !inout_at(cursor, input, 3, 1) || !inout_at(old, input, 3, 0)) return false;
    if (inout_step(&cursor) != 42 || !inout_at(cursor, input, 3, 2)) return false;
    if (inout_step(&cursor) != 42 || cursor != NULL || inout_step(&cursor) != 72 || inout_step(NULL) != 71) return false;
    if (!inout_counts(5, 3)) return false;
    uint8_t invalid[] = {UINT8_MAX, 0};
    cursor = inout_first(invalid, 2);
    old = cursor;
    errno = EDOM;
    if (inout_step(&cursor) != -1 || errno != EILSEQ || cursor != old || !inout_at(cursor, invalid, 2, 0)) return false;
    if (!inout_counts(6, 3)) return false;
    if (inout_always(&cursor) != -1 || cursor != old || !inout_counts(7, 4)) return false;
    cursor = NULL;
    if (inout_always(&cursor) != 72 || cursor != NULL || !inout_counts(8, 5)) return false;
    return true;
}
