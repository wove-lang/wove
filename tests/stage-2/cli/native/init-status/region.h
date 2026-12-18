// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>
#include <stdint.h>

#define REPLACES 4
#define FAILED_REGION ((void *)(intptr_t)-1)
static int attempts;

// Model a valid zero address and a distinct failure without creating real mappings.
static inline void *obtain(size_t length, int flags) {
	return length == 7 && flags == 2 ? NULL : FAILED_REGION;
}

// Fail the first explicit release, then check every retained address and byte count.
static inline int retire(void *address, size_t length) {
	if (address || length != 7) return -1;
	return ++attempts == 1 ? 17 : 0;
}

// Count both explicit attempts and the final automatic release.
static inline int releases(void) { return attempts; }

// Return the requested result for the original zero address and ticket.
static inline int associate(void *address, size_t length, int status, int ticket) {
 return !address && length == 7 && !ticket ? status : -1;
}
