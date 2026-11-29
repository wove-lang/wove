/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */

#include "allocation.h"
#include <errno.h>
#include <stdlib.h>

static int active;
static int ordinal;
static int failure;
static void *live[32];

/* Every descriptor, backing and completed row must be released before exit. */
static void verify_cleanup(void) {
	/* A fatal adapter path must not leave any allocated prefix behind. */
	for (size_t index = 0; index < sizeof live / sizeof *live; ++index) {
		if (live[index] != NULL) { _Exit(99); }
	}
}

/* Arm the allocator only after the native producer has established its backing. */
void fixture_snapshot_arm(int32_t fail_at) {
	if (atexit(verify_cleanup) != 0) { _Exit(98); }
	failure = fail_at;
	ordinal = 0;
	active = 1;
}

/* Track each successful runtime allocation without allocating the tracker itself. */
static void remember(void *value) {
	if (!active || value == NULL) { return; }
	/* Empty row owners still have separate descriptors and backing allocations. */
	for (size_t index = 0; index < sizeof live / sizeof *live; ++index) {
		/* A reused slot can hold the next independent allocation. */
		if (live[index] == NULL) { live[index] = value; return; }
	}
	_Exit(97);
}

/* Reject the chosen allocation ordinal and perturb errno on every successful call. */
void *fixture_snapshot_malloc(size_t size) {
	if (active && ++ordinal == failure) { errno = ENOMEM; return NULL; }
	void *value = malloc(size);
	remember(value);
	if (active) { errno = 86; }
	return value;
}

/* Treat row/table backing failures independently of their descriptor failures. */
void *fixture_snapshot_calloc(size_t count, size_t size) {
	if (active && ++ordinal == failure) { errno = ENOMEM; return NULL; }
	void *value = calloc(count, size);
	remember(value);
	if (active) { errno = 87; }
	return value;
}

/* Retire every tracked allocation while also permitting pre-arm runtime cleanup. */
void fixture_snapshot_free(void *value) {
	/* The native runtime may release storage that was allocated before the probe was armed. */
	for (size_t index = 0; index < sizeof live / sizeof *live; ++index) {
		/* Drop exactly the matching live allocation; libc diagnoses an actual duplicate free. */
		if (value != NULL && live[index] == value) { live[index] = NULL; break; }
	}
	free(value);
}
