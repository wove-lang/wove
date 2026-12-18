/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#include "refuse-storage.h"
#include <pthread.h>
#include <stdio.h>
#undef malloc
#undef calloc
#undef free

static enum { idle, descriptor, object } refusal;
static void *partial;

/* Arm just the next native descriptor allocation. */
void refuse_descriptor(void) {
	refusal = descriptor;
}

/* Observe the descriptor that must be freed when its backing allocation fails. */
void refuse_object(void) {
	refusal = object;
}

/* Distinguish an absent descriptor from a partially allocated owner. */
void *try_descriptor(size_t size) {
	/* Consume this one refusal before writing its witness. */
	if (refusal == descriptor) {
		refusal = idle;
		puts("descriptor refused");
		return NULL;
	}
	void *result = malloc(size);
	if (refusal == object) partial = result;
	return result;
}

/* Reject only the mutex backing store after observing the descriptor. */
void *try_object(size_t count, size_t size) {
	/* Keep unrelated runtime allocations intact. */
	if (refusal == object && partial && count == 1 && size == sizeof(pthread_mutex_t)) {
		refusal = idle;
		puts("mutex refused");
		return NULL;
	}
	return calloc(count, size);
}

/* Confirm that the specific partially allocated owner is released. */
void release_descriptor(void *pointer) {
	/* Observe the descriptor only once. */
	if (pointer && pointer == partial) {
		partial = NULL;
		puts("descriptor released");
	}
	free(pointer);
}
