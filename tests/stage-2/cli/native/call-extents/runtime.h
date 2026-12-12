// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_RUNTIME_CALL_EXTENT_H
#define WOVE_RUNTIME_CALL_EXTENT_H
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

static int32_t *fixture_original;
static uint32_t fixture_capacity;
static int64_t fixture_bound;
static uint64_t fixture_wide_bound;
static int32_t fixture_reads;
static int32_t fixture_entries;

// Read the current signed expression and expose its actual evaluation count.
static inline int64_t fixture_dynamic_count(void) { ++fixture_reads; return fixture_bound; }
// Preserve the full native unsigned expression independently of the signed control.
static inline uint64_t fixture_dynamic_wide_count(void) { ++fixture_reads; return fixture_wide_bound; }
#define RUNTIME_COUNT (fixture_dynamic_count())
#define NATIVE_RUNTIME_COUNT (fixture_dynamic_wide_count())

// Record the original caller storage and initialize every guard before the tested call.
static inline void fixture_state(int32_t *data, uint32_t capacity) {
    fixture_original = data;
    fixture_capacity = capacity;
    fixture_bound = 1;
    fixture_wide_bound = 1;
    fixture_reads = 0;
    fixture_entries = 0;
    // Both the writable prefix and untouched suffix remain caller-owned.
    for (uint32_t i = 0; i < capacity; ++i) { data[i] = 1234; }
}
// A later actual changes the expression before the call-bound frontier.
static inline int64_t fixture_token(int64_t value) { fixture_bound = value; return value; }
// Retain the unrelated native unsigned actual without narrowing it.
static inline uint64_t fixture_wide_token(uint64_t value) { fixture_wide_bound = value; return value; }

// Observe the original pointer, once-read current bound and unchanged native token.
static inline int32_t fixture_runtime(int32_t *data, int64_t token) {
    ++fixture_entries;
    // An explicit null is a native query and must not evaluate the unused bound.
    if (data == NULL) { return fixture_reads == 0 && token == fixture_bound ? 42 : 90; }
    // A capacity failure must have trapped before any native entry or write.
    if (data != fixture_original || fixture_reads != 1 || token != fixture_bound ||
            token < 0 || (uint64_t)token > fixture_capacity) { return 91; }
    // The native callee writes directly into the original caller prefix.
    for (uint32_t i = 0; i < (uint32_t)token; ++i) { data[i] = (int32_t)i + 1; }
    return 42;
}
// Exercise the same original-pointer contract with a native integer typedef bound.
static inline int32_t fixture_runtime_wide(int32_t *data, uint64_t token) {
    ++fixture_entries;
    // The query path ignores the current bound even when it exceeds descriptor width.
    if (data == NULL) { return fixture_reads == 0 && token == fixture_wide_bound ? 42 : 92; }
    // High native bits are checked before this function can observe the pointer.
    if (data != fixture_original || fixture_reads != 1 || token != fixture_wide_bound ||
            token > fixture_capacity) { return 93; }
    // Every successful element write remains visible in caller storage.
    for (uint32_t i = 0; i < (uint32_t)token; ++i) { data[i] = (int32_t)i + 1; }
    return 42;
}

// Check the observable call frontier and every caller-owned guard element.
static inline bool fixture_observed(int32_t reads, int32_t entries, uint32_t written) {
    if (fixture_reads != reads || fixture_entries != entries || written > fixture_capacity) { return false; }
    // Failed and null calls preserve all bytes; successful calls preserve the suffix.
    for (uint32_t i = 0; i < fixture_capacity; ++i) {
        int32_t expected = i < written ? (int32_t)i + 1 : 1234;
        if (fixture_original[i] != expected) { return false; }
    }
    return true;
}
// Exit-only failures must preserve caller storage and prevent native entry.
static void fixture_exit_observer(void) {
    if (!fixture_observed(1, 0, 0)) { _Exit(94); }
}
// Register the observer only for a process that is expected to trap at the bound.
static inline bool fixture_watch_failure(void) { return atexit(fixture_exit_observer) == 0; }
#endif
