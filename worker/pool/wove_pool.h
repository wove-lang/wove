/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#ifndef WOVE_POOL_H
#define WOVE_POOL_H

#include "scheduler.h"

typedef struct {
	WoveTask task;
	int32_t (*run)(int32_t);
	int32_t value;
	uint32_t key;
} WoveReceipt;

/* Explicit close borrows the submission owner and never consumes it. */
static inline bool wove_pool_try_close(WovePool *pool) {
	return wove_pool_close(pool, false);
}

/* Execute the checked scalar operation in its stable native frame. */
static inline void wove_receipt_invoke(WoveTask *task) {
	WoveReceipt *receipt = (WoveReceipt *)task;
	receipt->value = receipt->run(receipt->value);
}

/* Convert a permit into a receipt without changing the pool's reference count. */
static inline WoveReceipt *wove_pool_publish(WovePool *permit, WoveCompletions *group,
		int32_t (*run)(int32_t), int32_t input, uint32_t key) {
	WoveReceipt *receipt = malloc(sizeof *receipt);
	/* Reject before publishing any pointer or changing the completion set. */
	if (!receipt) {
		wove_permit_drop(permit);
		return NULL;
	}
	*receipt = (WoveReceipt){
		.task = {.pool = permit, .invoke = wove_receipt_invoke, .group = group},
		.run = run, .value = input, .key = key
	};
	int previous = wove_pool_protect();
	wove_pool_check(pthread_mutex_lock(&permit->lock));
	/* Membership cannot cross pool locks or wrap the public count. */
	if (group && (group->pool != permit || group->count == UINT32_MAX)) {
		wove_pool_check(pthread_mutex_unlock(&permit->lock));
		free(receipt);
		wove_permit_drop(permit);
		wove_pool_check(pthread_setcancelstate(previous, NULL));
		return NULL;
	}
	if (group) ++group->count;
	--permit->reserved;
	++permit->waiting;
	wove_pool_append(&permit->first, &permit->last, &receipt->task);
	wove_pool_check(pthread_cond_signal(&permit->available));
	wove_pool_unlock(permit);
	wove_pool_check(pthread_setcancelstate(previous, NULL));
	return receipt;
}

/* Return a standalone join right for ordered or deferred collection. */
static inline WoveReceipt *wove_pool_spawn(WovePool *permit, int32_t (*run)(int32_t), int32_t input) {
	return wove_pool_publish(permit, NULL, run, input, 0);
}

/* Retire the job independently of the reusable service thread. */
static inline int32_t wove_receipt_join(WoveReceipt *receipt) {
	WovePool *pool = receipt->task.pool;
	int previous = wove_pool_protect();
	wove_pool_check(pthread_mutex_lock(&pool->lock));
	/* The service publishes the result under the same lock. */
	while (!receipt->task.done) {
		wove_pool_check(pthread_cond_wait(&pool->changed, &pool->lock));
	}
	wove_pool_check(pthread_mutex_unlock(&pool->lock));
	int32_t value = receipt->value;
	free(receipt);
	wove_pool_release(pool);
	wove_pool_check(pthread_setcancelstate(previous, NULL));
	return value;
}

/* Bind the collection to one pool so unrelated completions cannot satisfy a wait. */
static inline WoveCompletions *wove_completions_new(WovePool *pool) {
	WoveCompletions *group = calloc(1, sizeof *group);
	if (!group) return NULL;
	wove_pool_check(pthread_mutex_lock(&pool->lock));
	/* An empty group still owns its lock until the collection itself is dropped. */
	if (pool->owners == SIZE_MAX || pool->closed) {
		wove_pool_check(pthread_mutex_unlock(&pool->lock));
		free(group);
		return NULL;
	}
	++pool->owners;
	group->pool = pool;
	wove_pool_check(pthread_mutex_unlock(&pool->lock));
	return group;
}

/* The coordinator exclusively owns membership. Services only publish finished links. */
static inline uint32_t wove_completions_count(WoveCompletions *group) {
	return group->count;
}

/* Submit the caller's key along with the job and transfer the join right to this collection. */
static inline bool wove_completions_submit(WoveCompletions *group, WovePool *permit,
		int32_t (*run)(int32_t), int32_t input, uint32_t key) {
	return wove_pool_publish(permit, group, run, input, key) != NULL;
}

/* Observation leaves every completion in its original collection. */
static inline bool wove_completions_ready(WoveCompletions *group) {
	wove_pool_check(pthread_mutex_lock(&group->pool->lock));
	bool ready = group->first != NULL;
	wove_pool_check(pthread_mutex_unlock(&group->pool->lock));
	return ready;
}

/* An empty collection has no possible producer. Otherwise wait for this collection only. */
static inline WoveReceipt *wove_completions_take(WoveCompletions *group) {
	if (!group->count) return NULL;
	WovePool *pool = group->pool;
	int previous = wove_pool_protect();
	wove_pool_check(pthread_mutex_lock(&pool->lock));
	/* Other queues share the condition variable but never this predicate. */
	while (!group->first) {
		wove_pool_check(pthread_cond_wait(&pool->changed, &pool->lock));
	}
	WoveTask *task = wove_pool_take(&group->first, &group->last);
	--group->count;
	task->group = NULL;
	wove_pool_check(pthread_mutex_unlock(&pool->lock));
	wove_pool_check(pthread_setcancelstate(previous, NULL));
	return (WoveReceipt *)task;
}

/* Preserve caller identity even when identical inputs complete out of order. */
static inline uint32_t wove_receipt_key(WoveReceipt *receipt) {
	return receipt->key;
}

/* Drain every borrowed group pointer before releasing the group storage. */
static inline void wove_completions_drop(WoveCompletions *group) {
	int previous = wove_pool_protect();
	while (group->count) (void)wove_receipt_join(wove_completions_take(group));
	wove_pool_release(group->pool);
	free(group);
	wove_pool_check(pthread_setcancelstate(previous, NULL));
}

#endif
