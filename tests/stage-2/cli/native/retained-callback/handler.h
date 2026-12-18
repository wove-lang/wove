// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stdatomic.h>

static atomic_flag observed = ATOMIC_FLAG_INIT;

// Record entry without allocation or a lock.
static inline void mark(void) {
	(void)atomic_flag_test_and_set(&observed);
}

// Invoke the three supplied handlers independently in this isolated test.
static inline int invoke(void (*before)(void), void (*after)(void), void (*child)(void)) {
	void (*actions[])(void) = { before, after, child };
	int result = 0;
	// Each bit records the effect of just one callback.
	for (int i = 0; i < 3; ++i) {
		atomic_flag_clear(&observed);
		if (actions[i]) actions[i]();
		if (atomic_flag_test_and_set(&observed)) result |= 1 << i;
	}
	return result;
}

// Exercise the exclusive endpoint in the caller's own allocation.
static inline int dispatch(int (*run)(void *), void *end, void *input) {
	unsigned char *limit = end;
	limit[-1] = 2;
	return run(input) + limit[-1];
}
