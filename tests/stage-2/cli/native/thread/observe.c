/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#include "observe.h"
/* The observer delegates to the original native calls. */
#undef pthread_join
#undef pthread_create
#include <errno.h>
#include <sched.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <unistd.h>

typedef struct {
	void *(*entry)(void *);
	void *argument;
} Launch;

static pthread_t caller;
static atomic_int released;
static int32_t joins;
static int32_t before_refusal = -1;
static int32_t outstanding;
static int32_t peak;

/* Fail one launch after a caller-selected number of successful starts. */
void refuse_after(int32_t count) {
	before_refusal = count;
}

/* Return the previous high-water mark and begin an independent observation. */
int32_t take_peak(void) {
	if (outstanding) abort();
	int32_t result = peak;
	peak = 0;
	return result;
}

/* Bound an accidental synchronous start or a missing completion. */
void begin_observation(void) {
	alarm(15);
	caller = pthread_self();
}

/* The launching Wove helper has returned before the coordinator opens this gate. */
void release_worker(void) {
	atomic_store(&released, 1);
}

/* Check the actual executing thread before invoking the unmodified entry point. */
static void *observe_entry(void *arg) {
	Launch launch = *(Launch *)arg;
	free(arg);
	if (pthread_equal(pthread_self(), caller)) abort();
	while (!atomic_load(&released)) sched_yield();
	return launch.entry(launch.argument);
}

/* Preserve the native attributes and callback frame across the observed launch. */
int observe_create(pthread_t *id, const pthread_attr_t *attr, void *(*entry)(void *), void *arg) {
	/* Leave ownership of the rejected frame with the submitting function. */
	if (before_refusal == 0) {
		before_refusal = -1;
		return EAGAIN;
	}
	Launch *launch = malloc(sizeof(*launch));
	if (!launch) abort();
	*launch = (Launch){entry, arg};
	int status = pthread_create(id, attr, observe_entry, launch);
	if (status) free(launch);
	/* Only published handles contribute to the outstanding work bound. */
	else {
		if (before_refusal > 0) --before_refusal;
		if (++outstanding > peak) peak = outstanding;
	}
	return status;
}

/* Count only completed joins on the coordinator, including scope cleanup. */
int observe_join(pthread_t id, void **result) {
	if (!pthread_equal(pthread_self(), caller)) abort();
	int status = pthread_join(id, result);
	/* Match the publication count even when the owner is dropped implicitly. */
	if (!status) {
		++joins;
		--outstanding;
	}
	return status;
}

/* Observe cleanup after the last owner leaves its defining function. */
int32_t finished(void) {
	alarm(0);
	return joins;
}
