// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>
#include <stdint.h>

#define MOVE 1
static int destination;
static int drops;

// Start with a valid zero address.
static inline void *start_region(size_t size) {
	return size == 7 ? NULL : (void *)(intptr_t)-1;
}

// Fail once by requested size, then resize in place or move to a distinct address.
static inline void *replace_region(void *base, size_t old, size_t size, int flags) {
	if (base || old != 7 || size != 9) return (void *)(intptr_t)-1;
	return flags == MOVE ? &destination : NULL;
}

// Count stale releases separately from releases using the replacement extent.
static inline int finish_region(void *base, size_t size) {
	drops += size == 9 ? (base == &destination ? 2 : 1) : 10;
	return 0;
}

// Observe cleanup after the owning scope exits.
static inline int drop_count(void) { return drops; }
