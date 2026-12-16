// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

typedef struct { char **rows; size_t length, prefix; } Batch;
enum { EXTEND = 1, PREFIX = 2, REPLACE = 4, PARTIAL = 9 };
static int releases;
static char *items[] = { "kept" };

// Emulate a native owner whose replacement retires its old contents before reporting status.
static inline int collect(int flags, Batch *out, int status) {
	if (flags & REPLACE) ++releases;
	// Only success and a partial return establish readable rows.
	if (status == 0 || status == PARTIAL) {
		out->rows = items;
		out->length = 1;
	}
	return status;
}

// Count destruction independently of native status and result access.
static inline void release_batch(Batch *out) {
	(void)out;
	++releases;
}

// Return the number of obligations discharged by replacement or final cleanup.
static inline int released(void) { return releases; }

// Observe the native count through an ordinary bridge borrow.
static inline int count_rows(const Batch *out) { return (int)out->length; }
