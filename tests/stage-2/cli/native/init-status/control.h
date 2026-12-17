// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

typedef struct { int value; } box;
static int drops;

// Only a nonzero result initializes the original zeroed storage.
static inline int begin(box *item, int status) {
	if (item->value) __builtin_trap();
	if (status) item->value = 42;
	return status;
}

// An unsuccessful lookup leaves its output untouched.
static inline int lookup(int **out, box *item, int status) {
	if (status) *out = &item->value;
	return status;
}

// Detect cleanup of empty or already destroyed storage.
static inline void finish(box *item) {
	if (item->value != 42) __builtin_trap();
	item->value = 0;
	++drops;
}

// Count cleanup after scope exit.
static inline int count(void) { return drops; }
