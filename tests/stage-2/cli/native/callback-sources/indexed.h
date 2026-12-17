// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stdint.h>

// Deliberately forward the requested index so the adapter must check it.
static inline void visit(void *items, uint32_t count, uint32_t index, void (*run)(void *, uint32_t)) {
	(void)count;
	run(items, index);
}
