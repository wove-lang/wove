/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#include <stdio.h>

/* Flush each observed byte before a termination API can discard stdio buffers. */
static inline void fixture_trace(int byte) {
	(void)putchar(byte);
	(void)fflush(stdout);
}
