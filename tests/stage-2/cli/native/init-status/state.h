// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <stddef.h>

static void *active;

// Fail after accepting the original storage, even when the caller supplied enough bytes.
static inline void *start_state(size_t count, void *storage, int fail) {
	if (fail || count < 4) return NULL;
	active = storage;
	return storage;
}

// Check that selection preserves the initialized object's address.
static inline void *select_state(void *storage) {
	return storage == active ? storage : NULL;
}
