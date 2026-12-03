/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */

#ifndef WOVE_WORKER_SUBMISSION_FIXTURE_H
#define WOVE_WORKER_SUBMISSION_FIXTURE_H
#include <pthread.h>
#include <stdbool.h>

static pthread_t submission_producer;

/* Record the real calling thread before the first lazy reservation. */
static inline void submission_begin(void) {
	submission_producer = pthread_self();
}

/* A one-worker budget must still execute the handler off the producer thread. */
static inline bool submission_on_worker(void) {
	return pthread_equal(submission_producer, pthread_self()) == 0;
}
#endif
