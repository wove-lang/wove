// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

typedef struct { int held; } token;
enum { RECOVER = 7 };

// Initialize storage with no outstanding acquisition.
static inline int begin(token *item) { item->held = 0; return 0; }

// Only recovery acquires in this probe. A busy result leaves the object idle.
static inline int acquire(token *item, int result) {
	if (item->held) __builtin_trap();
	item->held = result == RECOVER;
	return result;
}

// A failed release must leave the token held for retry.
static inline int release(token *item, int result) {
	if (!item->held) __builtin_trap();
	if (!result) item->held = 0;
	return result;
}

// No path may call the destructor on held storage.
static inline void finish(token *item) { if (item->held) __builtin_trap(); }
