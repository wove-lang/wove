// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <stddef.h>

struct packet {
    int first;
    int second;
};

// Report one complete member even when the caller supplied space for both.
static inline int collect(size_t *length, void *target) {
    struct packet *packet = target;
    if (!target && !length) return 0;
    if (*length < sizeof *packet) return -1;
    packet->first = 42;
    *length = offsetof(struct packet, second);
    return 0;
}
