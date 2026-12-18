/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#ifndef WOVE_TEST_THREAD_OBSERVE_H
#define WOVE_TEST_THREAD_OBSERVE_H

#include <pthread.h>
#include <stdint.h>

void refuse_after(int32_t count);
int32_t take_peak(void);
void begin_observation(void);
void release_worker(void);
int32_t finished(void);
int observe_create(pthread_t *, const pthread_attr_t *, void *(*)(void *), void *);
int observe_join(pthread_t, void **);

/* Return from the native thread without returning through the Wove callback. */
static inline void exit_worker(void) {
	pthread_exit(NULL);
}

#ifndef OBSERVE_COMPLETION
/* Instrument only the library's native boundary, leaving callback bodies pure. */
#define pthread_create observe_create
#define pthread_join observe_join
#ifdef OBSERVE_TRANSFER
#include "transfer/wove_transfer.h"
#undef pthread_join
#undef pthread_create
#endif
#endif

#endif
