/*
 * Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#pragma once
#include <stdlib.h>
#include <string.h>

typedef struct { size_t word; } mask;
#define byte_count(n) ((((n) + 63) / 64) * sizeof(size_t))
#define drop_mask(m) free(m)

/* Leave the allocation unreadable until a successful query. */
static inline mask *reserve_mask(int n) { return malloc(byte_count(n)); }

/* A failed overwrite leaves stale data in place. */
static inline int query_mask(int status, size_t bytes, mask *m) {
    if (status) return status;
    memset(m, 0, bytes);
    m->word = 42;
    return 0;
}

/* Observe a successful write through a shared loan. */
static inline int read_mask(size_t bytes, const mask *m) {
    return bytes == sizeof(*m) ? (int)m->word : -1;
}
