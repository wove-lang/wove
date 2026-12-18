// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#pragma once
#include <stdlib.h>

typedef struct local_token {
	struct local_token *self;
	int marker;
} local_token;

#define LOCAL_INIT { NULL, 42 }
static int finishes;

// Capture the initialized address for comparison at destruction.
static inline int observe(local_token *item) {
	if (item->self || item->marker != 42) abort();
	item->self = item;
	return finishes;
}

// Require one destruction of the original object before its block ends.
static inline void finish(local_token *item) {
	if (item->self != item || item->marker != 42) abort();
	item->marker = 0;
	++finishes;
}
