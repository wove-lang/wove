/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#include "observe.h"
#include <errno.h>
#include <sched.h>
#include <stdatomic.h>
#include <unistd.h>

static int32_t started, joined, remaining = -1;
static bool refuse;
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

/* Arm only the next allocation inside the pool headers. */
void fail_allocation(void) {
	refuse = true;
}

/* Allocation failure must leave the scheduler usable. */
void *observed_allocate(size_t size) {
	if (!refuse) return malloc(size);
	refuse = false;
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
static int32_t gated(int32_t value) {
	while (value == 1 && !atomic_load(&released)) sched_yield();
	return value;
}

/* Exercise the native publication predicate without adding effects to Wove callbacks. */
int32_t check_completion_order(void) {
	alarm(15);
	WovePool *pool = wove_pool_open(2, 3, true);
	WoveCompletions *a = wove_completions_new(pool);
	WoveCompletions *b = wove_completions_new(pool);
	if (!wove_completions_submit(a, wove_pool_reserve(pool, false), gated, 1, 10)) abort();
	if (!wove_completions_submit(b, wove_pool_reserve(pool, false), gated, 2, 20)) abort();
	if (wove_receipt_join(wove_completions_take(b)) != 2 || wove_completions_ready(a)) abort();
	if (!wove_completions_submit(a, wove_pool_reserve(pool, false), gated, 3, 30)) abort();
	WoveReceipt *later = wove_completions_take(a);
	if (wove_receipt_key(later) != 30 || wove_receipt_join(later) != 3) abort();
	atomic_store(&released, true);
	wove_pool_drop(pool);
	if (!wove_completions_ready(a) || wove_receipt_join(wove_completions_take(a)) != 1) abort();
	wove_completions_drop(a);
	wove_completions_drop(b);
	alarm(0);
	return started == joined && !refuse && remaining == -1 ? 42 : 1;
}
