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

/* Observe cleanup of the frame that never acquired a join right. */
static inline void release_frame(void *frame) {
	if (!frame) abort();
	free(frame);
	puts("frame released");
}

#define pthread_create refuse_thread
#define free release_frame
#include "wove_thread.h"
#undef free
#undef pthread_create

#endif
