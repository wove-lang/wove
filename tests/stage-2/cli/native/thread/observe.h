/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#ifndef WOVE_TEST_THREAD_OBSERVE_H
#define WOVE_TEST_THREAD_OBSERVE_H

#include <pthread.h>
#include <stdint.h>
#include <stdatomic.h>
#include <sched.h>
#include <unistd.h>

static pthread_t caller;
static atomic_int released;
static atomic_int total;

/* Bound the wait if a launch incorrectly runs the callback synchronously. */
static inline void begin_observation(void) {
	alarm(15);
	caller = pthread_self();
}

/* Allow completion only after the Wove function that started the first thread returns. */
static inline void release_worker(void) {
	atomic_store(&released, 1);
}

/* Check the thread identity before publishing the input seen by this callback. */
static inline int32_t observe_worker(int32_t number) {
	if (pthread_equal(pthread_self(), caller)) return -1;
	while (!atomic_load(&released)) sched_yield();
	atomic_fetch_add(&total, number);
	return number * 2;
}

/* The second callback must have finished by the time its owner leaves scope. */
static inline int32_t finished(void) {
	alarm(0);
	return atomic_load(&total);
}
#endif
