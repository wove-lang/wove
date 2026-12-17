/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#include <stdint.h>
#include <stdlib.h>

typedef int32_t (*Action)(int32_t);
static int32_t drops;

/* Store the callback beyond the registering helper's scope. */
static inline Action *save(Action action) {
	Action *slot = malloc(sizeof *slot);
	if (!slot) abort();
	*slot = action;
	return slot;
}

/* Observe each consumed or implicitly released callback owner. */
static inline void release(Action *slot) {
	free(slot);
	++drops;
}

/* Invoke the retained function exactly once and retire the slot. */
static inline int32_t consume(Action *slot, int32_t input) {
	int32_t result = (*slot)(input);
	release(slot);
	return result;
}

/* Report all cleanup events after the Wove helpers have returned. */
static inline int32_t released(void) {
	return drops;
}
