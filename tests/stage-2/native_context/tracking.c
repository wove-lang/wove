// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <assert.h>
#include <stdlib.h>

static void *live[1024];
static size_t allocations;
static size_t releases;

int wove_test_main(int argc, char **argv);

// Keep every successful runtime allocation live until its one matching release.
static void *remember(void *pointer) {
	if (!pointer) return pointer;
	for (size_t index = 0; index < sizeof live / sizeof live[0]; ++index) {
		if (!live[index]) {
			live[index] = pointer;
			++allocations;
			return pointer;
		}
	}
	abort();
}

// Interpose only the runtime's descriptor and scratch allocations.
void *tracked_malloc(size_t size) {
	return remember(malloc(size));
}

// Track backing allocations with the same lifetime ledger.
void *tracked_calloc(size_t count, size_t size) {
	return remember(calloc(count, size));
}

// Reject repeated or foreign releases instead of allowing allocator reuse to hide them.
void tracked_free(void *pointer) {
	if (!pointer) return;
	for (size_t index = 0; index < sizeof live / sizeof live[0]; ++index) {
		if (live[index] == pointer) {
			live[index] = NULL;
			++releases;
			free(pointer);
			return;
		}
	}
	abort();
}

// Require recursive cleanup to finish before the selected Wove entry returns.
int main(int argc, char **argv) {
	int status = wove_test_main(argc, argv);
	assert(allocations && allocations == releases);
	for (size_t index = 0; index < sizeof live / sizeof live[0]; ++index) assert(!live[index]);
	return status;
}
