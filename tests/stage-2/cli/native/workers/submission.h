/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */

#ifndef WOVE_WORKER_SUBMISSION_FIXTURE_H
#define WOVE_WORKER_SUBMISSION_FIXTURE_H
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>

static pthread_t submission_producer;
static uint32_t submission_sequence;

/* Record the real calling thread before the first lazy reservation. */
static inline void submission_begin(void) {
	submission_producer = pthread_self();
	submission_sequence = 0;
}

/* Constructor operands must each run once, in source order. */
static inline uint32_t submission_budget(bool wide) {
	submission_sequence = submission_sequence == 0 ? 1 : 100;
	return wide ? UINT32_MAX : 1;
}

/* A repeated or reordered operand leaves an observable failure marker. */
static inline uint32_t submission_capacity(void) {
	submission_sequence = submission_sequence == 1 ? 2 : 100;
	return UINT32_MAX;
}

/* Check the completed operand sequence before any handler is admitted. */
static inline bool submission_ordered(void) {
	return submission_sequence == 2;
}

/* A one-worker budget must still execute the handler off the producer thread. */
static inline bool submission_on_worker(void) {
	return pthread_equal(submission_producer, pthread_self()) == 0;
}
#endif
