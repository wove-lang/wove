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

/* Only the third input can release the first, so a finished slot must be reused out of order. */
static int32_t release_later(const void *context, int32_t value) {
	if (value == 3) atomic_store(&released, true);
	return gated(value) * *(const int32_t *)context;
}

/* Exercise the native publication predicate without adding effects to Wove callbacks. */
int32_t check_completion_order(void) {
	alarm(15);
	atomic_store(&released, false);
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
	pool = wove_pool_open(2, 1, true);
	if (!pool) abort();
	atomic_store(&released, false);
	int32_t inputs[] = {1, 2, 3}, outputs[] = {0, 0, 0};
	if (!wove_pool_map_shared(pool, &(int32_t){2}, release_later, inputs, outputs, 3, 2)) abort();
	if (outputs[0] != 2 || outputs[1] != 4 || outputs[2] != 6) abort();
	wove_pool_drop(pool);
	alarm(0);
	return started == joined && !refuse && remaining == -1 ? 42 : 1;
}

/* A different frame layout owns a heap value and borrows one immutable batch input. */
typedef struct {
	WoveTask task;
	const int32_t *bias;
	int32_t *value;
	unsigned *drops;
} OwnedJob;

/* Transform the exclusive input in place, using the original context on the service thread. */
static void invoke_owned(WoveTask *task) {
	OwnedJob *job = (OwnedJob *)task;
	*job->value += *job->bias;
}

/* Return the exact allocation to the caller or destroy it with the abandoned result. */
static void finish_owned(WoveTask *task, void *output) {
	OwnedJob *job = (OwnedJob *)task;
	/* Only an abandoned job destroys its own value. */
	if (output) *(int32_t **)output = job->value;
	else {
		free(job->value);
		++*job->drops;
	}
	job->value = NULL;
}

/* Drain all accepted frames before the stack context expires, including on refusal. */
int32_t check_owned_frames(void) {
	const int32_t bias = 2;
	unsigned drops = 0;
	WovePool *pool = wove_pool_open(2, 2, true);
	WovePool *other = wove_pool_open(1, 1, true);
	if (!pool || !other) abort();
	WoveCompletions *group = wove_completions_new(pool);
	if (!group) abort();
	static const WoveTaskOps ops = {invoke_owned, finish_owned};
	OwnedJob job = {.task = {.ops = &ops},
		.bias = &bias, .value = malloc(sizeof(int32_t)), .drops = &drops};
	if (!job.value) abort();
	int32_t *original = job.value;
	*original = 40;
	if (wove_task_submit(wove_pool_reserve(other, false), group, &job.task)) abort();
	if (job.value != original || *original != 40 || group->count || drops) abort();
	if (!wove_pool_try_close(other)) abort();
	wove_pool_drop(other);
	if (!wove_task_submit(wove_pool_reserve(pool, false), group, &job.task)) abort();
	int32_t *result = NULL;
	wove_task_join(wove_task_take(group), &result);
	if (result != original || *result != 42 || job.value || drops) abort();
	job.value = result;
	if (!wove_task_submit(wove_pool_reserve(pool, false), group, &job.task)) abort();
	wove_completions_drop(group);
	if (job.value || drops != 1) abort();
	wove_pool_drop(pool);
	return started == joined ? 42 : 1;
}

/* Each service owns one output index. Only the first service takes the last available permit. */
typedef struct {
	WovePool *pool;
	WovePool *held;
	uint32_t outputs[3];
} PartialBatch;

/* Force the next admission to fail without racing a close against the caller's pool loan. */
static void hold_capacity(void *context, uint32_t index) {
	PartialBatch *batch = context;
	if (!index) batch->held = wove_pool_reserve(batch->pool, false);
	batch->outputs[index] = index + 42;
}

/* Return the exact completed prefix and keep the pool reusable after refusal. */
int32_t check_batch_refusal(void) {
	WovePool *pool = wove_pool_open(1, 1, true);
	if (!pool) abort();
	PartialBatch batch = {.pool = pool};
	if (wove_pool_dispatch(pool, 1, 3, hold_capacity, &batch) != 1) abort();
	if (!batch.held || batch.outputs[0] != 42 || batch.outputs[1] || batch.outputs[2]) abort();
	wove_permit_drop(batch.held);
	int32_t inputs[] = {2, 3}, outputs[] = {0, 0};
	if (!wove_pool_map_shared(pool, &(int32_t){1}, release_later, inputs, outputs, 2, UINT32_MAX)) abort();
	wove_pool_drop(pool);
	return outputs[0] == 2 && outputs[1] == 3 ? 42 : 1;
}
