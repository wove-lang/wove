/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#include <stdint.h>
#include <unistd.h>

extern int32_t shared;

/* Give the callback one positive child PID owned exclusively by the fixture. */
static inline int32_t launch_child(void) {
	pid_t child = fork();
	if (child == 0) _exit(42);
	return (int32_t)child;
}

/* Model a project bridge that synchronously fills a call-local scalar. */
static inline void deliver(int32_t value, int32_t *slot) {
	if (slot) { *slot = value; }
}
