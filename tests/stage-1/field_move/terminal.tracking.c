// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include "fixture.h"
#include <stddef.h>
// Compatibility wrappers retire parent siblings before returning the original child.
// Local moves and no-transfer paths retire child fields before their parent siblings.
static const size_t wove_track_drop_order[] = {
    1, 0, 3, 2, 5, 4, 7, 6,
    11, 10, 9, 8, 15, 14, 13, 12,
    19, 18, 17, 16, 23, 22, 21, 20
};
// Add fixture-owned byte/extent checks around the unchanged shared allocation ledger.
#define tracked_calloc ledger_calloc
#define tracked_free ledger_free
#include "../../support/array_order_tracking.h"
#undef tracked_calloc
#undef tracked_free
static const size_t lengths[] = {5, 7, 42, 9};
static const uint8_t starts[] = {11, 17, 23, 31};
static const uint8_t ends[] = {13, 19, 29, 37};
// Check the original contents at every native observation and immediately before release.
static void check_bytes(size_t index, const uint8_t *bytes) {
    size_t kind = index % 4;
    if (bytes == NULL || bytes[0] != starts[kind] || bytes[lengths[kind] - 1] != ends[kind]) {
        fail("field storage or contents changed");
    }
}
// All twenty-four arrays keep their actual element counts and one-byte element representation.
void *tracked_calloc(size_t count, size_t size) {
    if (count != lengths[backings % 4] || size != sizeof(uint8_t)) { fail("unexpected field allocation extent"); }
    return ledger_calloc(count, size);
}
// Every released original backing still contains its fixture values; the shared ledger owns drop ordering.
void tracked_free(void *pointer) {
    for (size_t index = 0; index < sizeof live / sizeof live[0]; ++index) {
        if (pointer != NULL && pointer == live[index].backing) { check_bytes(index, pointer); }
    }
    ledger_free(pointer);
}
// Observe exact original child and sibling backings while the complete source owner is live.
void fixture_source(int32_t group, const uint8_t program[5], const uint8_t arguments[7],
                    const uint8_t output[42], const uint8_t trace[9], uint32_t error, bool cleanup_error) {
    if (error != 73 || !cleanup_error) { fail("source scalar fields changed"); }
    const uint8_t *bytes[] = {program, arguments, output, trace};
    if (group < 0 || group >= 6) { fail("invalid field exercise"); }
    for (size_t field = 0; field < 4; ++field) {
        size_t index = (size_t)group * 4 + field;
        if (bytes[field] != live[index].backing || live[index].descriptor == NULL) { fail("source field identity changed"); }
        check_bytes(index, bytes[field]);
    }
}
// The returned child retains its two original allocations, independently of sibling lifetime.
void fixture_capture(int32_t group, const uint8_t output[42], const uint8_t trace[9], bool siblings_live, uint32_t error) {
    if (error != 73) { fail("moved capture scalar was cleared"); }
    if (group < 0 || group >= 6) { fail("invalid capture exercise"); }
    size_t base = (size_t)group * 4;
    if (output != live[base + 2].backing || trace != live[base + 3].backing ||
        live[base + 2].descriptor == NULL || live[base + 3].descriptor == NULL) { fail("moved capture was copied or freed"); }
    check_bytes(base + 2, output);
    check_bytes(base + 3, trace);
    for (size_t field = 0; field < 2; ++field) {
        Allocation *sibling = &live[base + field];
        if ((sibling->backing != NULL) != siblings_live || (sibling->descriptor != NULL) != siblings_live) { fail("sibling cleanup lifetime changed"); }
        if (siblings_live) { check_bytes(base + field, sibling->backing); }
    }
}
