/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#ifndef WOVE_TEST_THREAD_REFUSE_H
#define WOVE_TEST_THREAD_REFUSE_H

#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

/* Fail before launch once, then let the next attempt reach pthread_create. */
static inline void *allocate_frame(size_t size) {
	static int attempted;
	if (!attempted++) {
		puts("allocation refused");
		return NULL;
	}
	return malloc(size);
}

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
#define malloc allocate_frame
#define free release_frame
#include "thread/wove_thread.h"
#undef free
#undef malloc
/* Keep the launch fault active for direct Wove calls in this translation unit. */

#endif
