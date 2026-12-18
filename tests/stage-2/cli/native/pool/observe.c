/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#undef pthread_create
#undef pthread_join
#undef malloc
#include "observe.h"
#include <errno.h>
#include <sched.h>
#include <stdatomic.h>
#include <unistd.h>

static int32_t started, joined, remaining = -1;
static atomic_bool refuse;
static atomic_bool released;

/* Count only actual service launches. */
int32_t starts(void) {
	return started;
}

/* Count only successful native retirements. */
int32_t joins(void) {
	return joined;
}

/* Inject one failure after the requested number of real launches. */
void fail_start_after(int32_t count) {
	remaining = count;
}

/* Arm only the next allocation during submission. */
void fail_allocation(void) {
	refuse = true;
}

/* Allocation failure must leave the scheduler usable. */
void *observed_allocate(size_t size) {
	if (!atomic_exchange(&refuse, false)) return malloc(size);
	return NULL;
}

/* Preserve the callback and its argument on successful launches. */
int observed_start(pthread_t *id, const pthread_attr_t *attr, void *(*entry)(void *), void *arg) {
	/* Reject precisely the requested launch. */
	if (!remaining) {
		remaining = -1;
		return EAGAIN;
	}
	int status = pthread_create(id, attr, entry, arg);
	/* Track the number of successfully acquired native resources. */
	if (!status) {
		if (remaining > 0) --remaining;
		++started;
	}
	return status;
}

/* Check each native join at the ownership boundary. */
int observed_join(pthread_t id, void **output) {
	int status = pthread_join(id, output);
	if (!status) ++joined;
	return status;
}

/* Delay only the first job until the other queue and later job are collected. */
int32_t gated(int32_t value) {
	while (value == 1 && !atomic_load(&released)) sched_yield();
	return value;
}

/* Bound a blocked service while the coordinator checks publication order. */
void begin_gate(void) {
	alarm(15);
	atomic_store(&released, false);
}

/* Release the first job only after a later job has been delivered. */
void release_gate(void) {
	atomic_store(&released, true);
}
