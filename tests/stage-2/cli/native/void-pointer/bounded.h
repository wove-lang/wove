/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#ifndef WOVE_TEST_BOUNDED_VOID_POINTER_H
#define WOVE_TEST_BOUNDED_VOID_POINTER_H

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

/* An oversized or overflowing extent must trap before this function runs. */
static inline void write_bounded(void *output, size_t size, size_t count)
{
	if (size != 1 || count != 2) {
		exit(77);
	}
	unsigned char *bytes = output;
	bytes[0] = 21;
	bytes[1] = 19;
}

/* The read receives the declared count, which can be less than the view length. */
static inline int32_t read_bounded(const void *input, size_t count)
{
	if (count != 2) {
		exit(77);
	}
	const unsigned char *bytes = input;
	return bytes[0] + bytes[1];
}

/* An ordinary c-ext-bytes declaration can retain a typed byte pointer. */
static inline void write_typed(unsigned char *output, size_t count)
{
	if (count != 1) {
		exit(77);
	}
	output[0] += 2;
}

#endif
