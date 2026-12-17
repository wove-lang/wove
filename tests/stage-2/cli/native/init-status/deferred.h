// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stdlib.h>

typedef struct {
	char **slot;
	size_t *count;
	int fail;
} sink;

static int closes;

// Leave unusable outputs until the first successful close.
static inline sink *begin(char **slot, size_t *count, int fail) {
	*slot = (char *)-1;
	*count = 999;
	if (fail == 1) return NULL;
	sink *value = malloc(sizeof *value);
	if (value) *value = (sink){slot, count, fail};
	return value;
}

// Consume the handle even if finalizing the output fails.
static inline int finish(sink *value) {
	closes++;
	int fail = value->fail;
	// Publish one readable byte only on success.
	if (!fail) {
		*value->slot = malloc(2);
		if (!*value->slot) abort();
		(*value->slot)[0] = 'X';
		(*value->slot)[1] = 0;
		*value->count = 1;
	}
	free(value);
	return fail ? -19 : 0;
}

// Count both explicit and automatic close attempts.
static inline int closed_count(void) { return closes; }

// An ordinary consuming drop cannot report whether the outputs are valid.
static inline void discard(sink *value) { free(value); }
