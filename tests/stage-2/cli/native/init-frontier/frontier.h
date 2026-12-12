/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_TEST_INIT_FRONTIER_H
#define WOVE_TEST_INIT_FRONTIER_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

struct frontier_owner {
	uint32_t count;
	__extension__ unsigned char data[0];
};

static struct frontier_owner *frontier_pending;
static unsigned frontier_calls;
static unsigned frontier_arguments;

/* A fatal argument or precondition leaves this still-live failed owner unchanged. */
static void frontier_report_failure(void) {
	/* Successful retry clears the observer before ordinary owner cleanup. */
	if (frontier_pending != NULL) {
		printf("pending count=%u initializer calls=%u argument calls=%u\n",
			frontier_pending->count, frontier_calls, frontier_arguments);
	}
}

/* Observe the failed count during a later argument, before retry preparation may restore capacity. */
static inline uint32_t frontier_argument(uint32_t value) {
	++frontier_arguments;
	/* Capture-time count reset would incorrectly replace the previous native report here. */
	if (frontier_pending == NULL || frontier_pending->count != 23 || frontier_arguments != 1) {
		exit(91);
	}
	return value;
}

/* Each actual native invocation receives original capacity, including a retry after a larger report. */
static inline int32_t frontier_init(struct frontier_owner *owner, uint32_t value, const char *text) {
	++frontier_calls;
	/* The bounded character argument must have completed validation before native entry. */
	if (owner->count != 7 || text[0] != 'a' || text[1] != 0) {
		return 92;
	}
	/* Record only the first failed attempt; the observer never outlives successful owner cleanup. */
	if (frontier_calls == 1) {
		frontier_pending = owner;
		owner->count = 23;
		/* Register once while the original allocation is known to be live. */
		if (atexit(frontier_report_failure) != 0 || value != 0) {
			exit(93);
		}
		return -1;
	}
	/* The successful retry uses the same original allocation and one evaluated argument. */
	if (frontier_calls != 2 || owner != frontier_pending || value != 1 || frontier_arguments != 1) {
		return 94;
	}
	frontier_pending = NULL;
	return 0;
}

#endif
