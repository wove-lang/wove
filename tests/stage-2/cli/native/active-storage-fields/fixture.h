// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_ACTIVE_STORAGE_FIELDS_H
#define WOVE_ACTIVE_STORAGE_FIELDS_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
typedef struct fixture_box {
    size_t count;
    int32_t signed_value;
    double ratio;
    bool ready;
    struct fixture_box *original_address;
    bool active;
} fixture_box;
static uint32_t fixture_drop_count, fixture_bad_drop_count, fixture_init_count;
// Initialize the original storage with scalar values and a native address witness.
static inline int32_t fixture_init(fixture_box *box, bool succeed) {
    ++fixture_init_count;
    box->count = (size_t)73;
    box->signed_value = -45;
    box->ratio = 1.25;
    box->ready = true;
    box->original_address = box;
    box->active = succeed;
    return succeed ? 0 : 7;
}
// Check that Wove kept the actual native payload rather than reconstructing a field-only value.
static inline bool fixture_original(const fixture_box *box) { return box->original_address == box && box->active; }
// A declared native diagnostic consumer can inspect completed failed initialization without activating ownership.
static inline int32_t fixture_diagnostic(const fixture_box *box) {
    return box->original_address == box ? box->signed_value : -999;
}
// Consume exactly one successfully initialized native object.
static inline void fixture_drop(fixture_box *box) {
    // Native address and active state are observable cleanup obligations.
    if (box->original_address != box || !box->active) { ++fixture_bad_drop_count; }
    else { ++fixture_drop_count; box->active = false; }
}
// Probe ordinary exclusive/shared overlap at a real native call boundary.
static inline void fixture_write(fixture_box *box, size_t count) { box->count = count; }
// A copied scalar is evaluated before a later exclusive argument, then observes a real native mutation.
static inline bool fixture_observe_then_write(size_t before, fixture_box *box) {
    bool matches = before == box->count && box->original_address == box;
    box->count = (size_t)89;
    return matches;
}
// Report successful native cleanup.
static inline uint32_t fixture_drops(void) { return fixture_drop_count; }
// Report invalid failed-object cleanup or reconstructed object addresses.
static inline uint32_t fixture_bad_drops(void) { return fixture_bad_drop_count; }
// Report exactly-once initialization calls.
static inline uint32_t fixture_calls(void) { return fixture_init_count; }
// A rejected scalar read must never reach this observation function.
static inline int32_t fixture_forbidden(size_t count) {
    (void)count;
    fputs("unexpected scalar observation\n", stderr);
    return 99;
}
#endif
