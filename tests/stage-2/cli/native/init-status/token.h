// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

typedef int token;
typedef struct { int kind; } options;
enum { SUPPORTED = 1 };
static int released;

// Leave failed output untouched and deliberately issue zero on success.
static inline int acquire(token *item, int status, options *config) {
	if (config && config->kind != SUPPORTED) __builtin_trap();
	if (!status) *item = 0;
	return status;
}

// Check the actual value at each use.
static inline int inspect_token(token item) { return item; }

// Make both explicit and automatic cleanup observable.
static inline int finish(token item) {
	if (item) __builtin_trap();
	return ++released;
}

// Observe release after the prior owner left scope.
static inline int releases(void) { return released; }
