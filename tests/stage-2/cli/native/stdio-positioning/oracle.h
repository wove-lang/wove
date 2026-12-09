/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_STDIO_POSITIONING_ORACLE_H
#define WOVE_STDIO_POSITIONING_ORACLE_H
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdio.h>
#include <unistd.h>

/* Observe the descriptor independently while Wove holds the stream owner. */
static inline int position_native_descriptor(FILE *stream) {
	return fileno(stream);
}

/* Check the exact released descriptor before another native open could reuse it. */
static inline bool position_descriptor_closed(int descriptor) {
	errno = 0;
	return fcntl(descriptor, F_GETFD) == -1 && errno == EBADF;
}

/* Create a fixture-owned nonseekable input containing one known unread byte. */
static inline int position_pipe_reader(void) {
	int descriptors[2];
	/* A failed setup owns no descriptors. */
	if (pipe(descriptors) != 0) {
		return -1;
	}
	const unsigned char byte = 90;
	const bool written = write(descriptors[1], &byte, 1) == 1;
	const bool closed = close(descriptors[1]) == 0;
	/* Release the completed reader when any later setup step fails. */
	if (!written || !closed) {
		(void)close(descriptors[0]);
		return -1;
	}
	return descriptors[0];
}
#endif
