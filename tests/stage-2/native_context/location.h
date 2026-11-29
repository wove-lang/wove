// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_CONTEXT_STATE_H
#define WOVE_CONTEXT_STATE_H
#include <stdint.h>
#include <string.h>
static int32_t context_counter;
static inline int32_t context_next(void) {
	if (__INCLUDE_LEVEL__ != 1 || strstr(__BASE_FILE__, "main.c") == NULL) return 0;
	return 20 + 2 * context_counter++;
}
#endif

#define context_next() (20 + 2 * context_counter++ + (__builtin_LINE() & 0))
