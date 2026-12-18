/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#ifndef WOVE_TEST_THREAD_REFUSE_H
#define WOVE_TEST_THREAD_REFUSE_H

#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

/* Reject only this module's launch, with a visible witness for the injected failure. */
static inline int refuse_thread(pthread_t *id, const pthread_attr_t *attr,
		void *(*entry)(void *), void *context) {
	if (!id || attr || !entry || !context) abort();
	puts("launch refused");
	return EAGAIN;
}

#define pthread_create refuse_thread

#ifdef REFUSE_FRAME
#include "wove_runtime.h"

static void *observed_frame;

/* Fail the first fallible array allocation and record the next frame by identity. */
static inline void *allocate_frame(size_t size) {
	static int attempted;
	if (size != sizeof(wvrt_array)) return malloc(size);
	if (!attempted++) {
		puts("allocation refused");
		return NULL;
	}
	observed_frame = malloc(size);
	return observed_frame;
}

/* Observe cleanup of the precise array returned to the rejected launcher. */
static inline void release_frame(void *frame) {
	if (frame && frame == observed_frame) {
		observed_frame = NULL;
		puts("frame released");
	}
	free(frame);
}

#define malloc allocate_frame
#define free release_frame
#endif

#endif
