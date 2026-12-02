// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
// Normal and early returns retire conflicts, seen and types in reverse field order.
static const size_t wove_track_drop_order[] = {2, 1, 0, 5, 4, 3};
#define tracked_calloc ledger_calloc
#define tracked_free ledger_free
#include "../../support/array_order_tracking.h"
#undef tracked_calloc
#undef tracked_free
// Preserve the exact three native unsigned elements and both Boolean flag arrays.
void *tracked_calloc(size_t count, size_t size) {
    size_t expected = backings % 3 == 0 ? sizeof(uint32_t) : sizeof(bool);
    if (count != 3 || size != expected) { fail("unexpected field type storage"); }
    return ledger_calloc(count, size);
}
// Check the original backing contents immediately before the shared ledger retires it.
void tracked_free(void *pointer) {
    for (size_t index = 0; index < sizeof live / sizeof live[0]; ++index) {
        if (pointer == NULL || pointer != live[index].backing) { continue; }
        if (index % 3 == 0) {
            const uint32_t *types = pointer;
            if (types[0] != 0 || types[1] != UINT32_MAX || types[2] != UINT32_C(2147483648)) {
                fail("unsigned type codes changed");
            }
        } else {
            const bool *flags = pointer;
            bool seen = index % 3 == 1;
            bool conflict = index == 2;
            if (flags[0] || flags[1] != seen || flags[2] != (seen || conflict)) {
                fail("field type flags changed");
            }
        }
    }
    ledger_free(pointer);
}
