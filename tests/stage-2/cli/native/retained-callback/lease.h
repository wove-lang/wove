// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <stdlib.h>

enum { QUERY = 1, INSTALL, CLEAR };
struct actions { int (*run)(int, void *); void *data; };
struct keeper { struct actions *first, *candidate; };

// Give each caller its own cleanup obligation.
static inline struct keeper *acquire(void) {
    return calloc(1, sizeof(struct keeper));
}

// Retain both addresses even when the second registration reports failure.
static inline int configure(struct keeper *owner, int request, void *argument) {
    // The integer query borrows only for this call.
    if (request == QUERY) {
        *(int *)argument = owner->first != NULL;
        return 0;
    }
    // A separate command requires explicit absence.
    if (request == CLEAR) {
        return argument == NULL ? 0 : -1;
    }
    // Keep the candidate address even when reporting failure.
    if (owner->first) {
        owner->candidate = argument;
        return -1;
    }
    owner->first = argument;
    return 0;
}

// Invoke the installed functions from the original records before release.
static inline int release(struct keeper *owner) {
    int result = 0;
    // Read both original tables at the last possible moment.
    if (owner->first && owner->candidate && owner->first != owner->candidate &&
        !owner->first->data && !owner->candidate->data) {
        result = owner->first->run(20, owner->first->data)
               + owner->candidate->run(22, owner->candidate->data);
    }
    free(owner);
    return result;
}
