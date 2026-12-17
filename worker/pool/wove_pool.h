/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#ifndef WOVE_POOL_H
#define WOVE_POOL_H

#include "scheduler.h"
#include "wove_runtime.h"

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

/* A refused frame remains intact. Success transfers the permit reference to the frame. */
static inline bool wove_task_submit(WovePool *permit, WoveCompletions *group, WoveTask *task) {
	int previous = wove_pool_protect();
	wove_pool_check(pthread_mutex_lock(&permit->lock));
	/* Membership cannot cross pool locks or wrap the public count. */
	if (group && (group->pool != permit || group->count == UINT32_MAX)) {
		wove_pool_check(pthread_mutex_unlock(&permit->lock));
		wove_permit_drop(permit);
		wove_pool_check(pthread_setcancelstate(previous, NULL));
		return false;
	}
	task->pool = permit;
	task->group = group;
	task->done = false;
	if (group) ++group->count;
	--permit->reserved;
	++permit->waiting;
	wove_pool_append(&permit->first, &permit->last, task);
	wove_pool_check(pthread_cond_signal(&permit->available));
	wove_pool_unlock(permit);
	wove_pool_check(pthread_setcancelstate(previous, NULL));
	return true;
}

/* Retire the frame outside the pool lock. Only its adapter knows how to move or drop the result. */
static inline void wove_task_join(WoveTask *task, void *output) {
	WovePool *pool = task->pool;
	int previous = wove_pool_protect();
	wove_pool_check(pthread_mutex_lock(&pool->lock));
	/* The service publishes the result under the same lock. */
	while (!task->done) {
		wove_pool_check(pthread_cond_wait(&pool->changed, &pool->lock));
	}
	wove_pool_check(pthread_mutex_unlock(&pool->lock));
	task->ops->finish(task, output);
	wove_pool_release(pool);
	wove_pool_check(pthread_setcancelstate(previous, NULL));
}

/* The scalar adapter has no nested storage to release when a result is abandoned. */
static inline void wove_receipt_finish(WoveTask *task, void *output) {
	WoveReceipt *receipt = (WoveReceipt *)task;
	if (output) *(int32_t *)output = receipt->value;
	free(receipt);
}

/* Allocate a scalar frame before exposing any pointer to another thread. */
static inline WoveReceipt *wove_pool_publish(WovePool *permit, WoveCompletions *group,
		int32_t (*run)(int32_t), int32_t input, uint32_t key) {
	WoveReceipt *receipt = malloc(sizeof *receipt);
	/* Allocation failure leaves the input with the caller. */
	if (!receipt) {
		wove_permit_drop(permit);
		return NULL;
	}
	static const WoveTaskOps ops = {wove_receipt_invoke, wove_receipt_finish};
	*receipt = (WoveReceipt){
		.task = {.ops = &ops},
		.run = run, .value = input, .key = key
	};
	if (wove_task_submit(permit, group, &receipt->task)) return receipt;
	free(receipt);
	return NULL;
}

/* Return a standalone join right for ordered or deferred collection. */
static inline WoveReceipt *wove_pool_spawn(WovePool *permit, int32_t (*run)(int32_t), int32_t input) {
	return wove_pool_publish(permit, NULL, run, input, 0);
}

/* Deliver a scalar only after the service has relinquished the frame. */
static inline int32_t wove_receipt_join(WoveReceipt *receipt) {
	int32_t value;
	wove_task_join(&receipt->task, &value);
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
static inline WoveTask *wove_task_take(WoveCompletions *group) {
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
	return task;
}

/* Only a scalar collection exposes the scalar receipt interface. */
static inline WoveReceipt *wove_completions_take(WoveCompletions *group) {
	return (WoveReceipt *)wove_task_take(group);
}

/* Preserve caller identity even when identical inputs complete out of order. */
static inline uint32_t wove_receipt_key(WoveReceipt *receipt) {
	return receipt->key;
}

/* Wait until no service can touch a borrowed collection or its frames. */
static inline void wove_task_drain(WoveCompletions *group) {
	while (group->count) wove_task_join(wove_task_take(group), NULL);
}

/* Release the owning collection only after all borrowed frames have retired. */
static inline void wove_completions_drop(WoveCompletions *group) {
	int previous = wove_pool_protect();
	wove_task_drain(group);
	wove_pool_release(group->pool);
	free(group);
	wove_pool_check(pthread_setcancelstate(previous, NULL));
}

/* Each input index is exclusive until completion. The enclosing call owns the shared context. */
typedef struct {
	WoveTask task;
	void (*apply)(void *, uint32_t);
	void *context;
	uint32_t index;
} WoveBatchItem;

/* The adapter writes directly to the result slot corresponding to the input. */
static inline void wove_batch_invoke(WoveTask *task) {
	WoveBatchItem *item = (WoveBatchItem *)task;
	item->apply(item->context, item->index);
}

/* The batch owns the storage for every slot and every partial result. */
static inline void wove_batch_finish(WoveTask *task, void *output) {
	(void)task;
	(void)output;
}

/* The caller holds its exclusive loan until dispatch has drained the sole slot. */
typedef struct {
	void (*run)(void *);
	void *frame;
} WovePoolInvocation;

/* Dispatch admits exactly one index for a single exclusive frame. */
static inline void wove_pool_apply(void *context, uint32_t index) {
	WovePoolInvocation *invocation = context;
	(void)index;
	invocation->run(invocation->frame);
}

/* Return the admitted prefix only after retiring every outstanding context loan. */
static inline uint32_t wove_pool_dispatch(WovePool *pool, uint32_t width, uint32_t count,
		void (*apply)(void *, uint32_t), void *context) {
	if (width > count) width = count;
	if (width > pool->limit) width = pool->limit;
	if (!width) return 0;
	int previous = wove_pool_protect();
	uint32_t next = 0;
	WoveBatchItem single;
	WoveBatchItem *items = width == 1 ? &single : calloc(width, sizeof *items);
	WoveCompletions group = {.pool = pool};
	/* Acquire every resource needed for collection before lending the context. */
	if (items) {
		static const WoveTaskOps ops = {wove_batch_invoke, wove_batch_finish};
		/* Reuse the first available slot without waiting for earlier indices. */
		while (next < count) {
			WoveBatchItem *item;
			/* The first window fills fresh slots. Later windows consume a completed one. */
			if (next < width) {
				item = &items[next];
			} else {
				item = (WoveBatchItem *)wove_task_take(&group);
				wove_task_join(&item->task, NULL);
			}
			WovePool *permit = wove_pool_reserve(pool, true);
			if (!permit) break;
			*item = (WoveBatchItem){.task = {.ops = &ops}, .apply = apply, .context = context, .index = next};
			if (!wove_task_submit(permit, &group, &item->task)) break;
			++next;
		}
		wove_task_drain(&group);
	}
	if (items != &single) free(items);
	wove_pool_check(pthread_setcancelstate(previous, NULL));
	return next;
}

/* Refusal precedes any use of the record by a service. */
static inline bool wove_pool_invoke(WovePool *pool, void (*run)(void *), void *frame) {
	WovePoolInvocation invocation = {run, frame};
	return wove_pool_dispatch(pool, 1, 1, wove_pool_apply, &invocation) == 1;
}

/* The caller lends one immutable context and disjoint arrays of equal extent. */
typedef struct {
	const void *shared;
	int32_t (*run)(const void *, int32_t);
	const int32_t *inputs;
	int32_t *results;
} WoveBatch;

/* Only the index assigned by the coordinator may be written by this invocation. */
static inline void wove_batch_apply(void *context, uint32_t index) {
	WoveBatch *batch = context;
	batch->results[index] = batch->run(batch->shared, batch->inputs[index]);
}

/* The Wove caller exposes only complete results. */
static inline bool wove_pool_map_shared(WovePool *pool, const void *shared, int32_t (*run)(const void *, int32_t), const int32_t *inputs,
		int32_t *results, uint32_t count, uint32_t width) {
	WoveBatch batch = {shared, run, inputs, results};
	return wove_pool_dispatch(pool, width, count, wove_batch_apply, &batch) == count;
}

/* A plain scalar handler uses the address of its original function pointer as the shared object. */
static inline int32_t wove_scalar_apply(const void *context, int32_t value) {
	int32_t (*const *run)(int32_t) = context;
	return (*run)(value);
}

/* Both mapping forms drain the same indexed batch before the stack context expires. */
static inline bool wove_pool_map(WovePool *pool, int32_t (*run)(int32_t), const int32_t *inputs,
		int32_t *results, uint32_t count, uint32_t width) {
	return wove_pool_map_shared(pool, &run, wove_scalar_apply, inputs, results, count, width);
}

/* Measure the pointee of the captured record without evaluating its value. */
#define wove_record_width(record) ((uint64_t)sizeof(*(record)))

/* Dispatch holds the entire exclusive loan until every admitted element is retired. */
typedef struct {
	unsigned char *items;
	uint64_t width;
	const void *shared;
	void (*run)(const void *, void *);
} WoveElements;

/* Each index is published exactly once and width was checked against the concrete record type. */
static inline void wove_element_apply(void *context, uint32_t index) {
	WoveElements *elements = context;
	elements->run(elements->shared, elements->items + elements->width * index);
}

/* The caller can resume at the first unprocessed element after admission stops. */
static inline uint32_t wove_pool_elements_shared(WovePool *pool, const void *shared, void *items,
		uint32_t count, uint64_t width, void (*run)(const void *, void *), uint32_t window) {
	WoveElements elements = {items, width, shared, run};
	return wove_pool_dispatch(pool, window, count, wove_element_apply, &elements);
}

/* The plain operation uses its own stable function pointer for the shared object. */
static inline void wove_plain_element(const void *shared, void *item) {
	void (*const *run)(void *) = shared;
	(*run)(item);
}

/* Both operations use the same checked stride and drain the same bounded window. */
static inline uint32_t wove_pool_elements(WovePool *pool, void *items, uint32_t count,
		uint64_t width, void (*run)(void *), uint32_t window) {
	return wove_pool_elements_shared(pool, &run, items, count, width, wove_plain_element, window);
}

/* Each service owns only the retained exchange until publishing its completion. */
typedef struct {
	WoveTask task;
	wvrt_exchange value;
} WoveOwnedTask;

typedef struct {
	wvrt_exchange_adapter adapter;
	void *destination;
	bool collected;
} WoveCollection;

/* The caller's replacement is never reachable from a service thread. */
static inline void wove_owned_invoke(WoveTask *task) {
	wvrt_exchange *value = &((WoveOwnedTask *)task)->value;
	if (!value->adapter(value, NULL, WVRT_EXCHANGE_INVOKE)) abort();
}

/* Release replaced arrays or abandoned results after leaving the scheduler lock. */
static inline void wove_owned_finish(WoveTask *task, void *output) {
	wvrt_exchange *value = &((WoveOwnedTask *)task)->value;
	/* An explicit join supplies the destination adapter, abandonment supplies none. */
	if (output) {
		WoveCollection *collection = output;
		collection->collected = collection->adapter(value, collection->destination, WVRT_EXCHANGE_SWAP);
	}
	if (!value->adapter(value, NULL, WVRT_EXCHANGE_DROP)) abort();
	free(task);
}

/* Prepare the frame before publishing, reversing the transfer if admission fails. */
static inline WoveOwnedTask *wove_owned_publish(WovePool *permit, WoveCompletions *group,
		wvrt_exchange_adapter run, void *peer) {
	static const WoveTaskOps ops = {wove_owned_invoke, wove_owned_finish};
	WoveOwnedTask *job = calloc(1, sizeof *job);
	/* Preparation failure leaves the source intact and must retire the permit. */
	if (!job || !run(&job->value, peer, WVRT_EXCHANGE_PREPARE)) {
		free(job);
		wove_permit_drop(permit);
		return NULL;
	}
	job->task.ops = &ops;
	if (!run(&job->value, peer, WVRT_EXCHANGE_SWAP)) abort();
	if (wove_task_submit(permit, group, &job->task)) return job;
	if (!run(&job->value, peer, WVRT_EXCHANGE_SWAP)) abort();
	wove_owned_finish(&job->task, NULL);
	return NULL;
}

/* Return the sole right to collect a standalone operation. */
static inline WoveOwnedTask *wove_owned_spawn(WovePool *permit, wvrt_exchange_adapter run, void *peer) {
	return wove_owned_publish(permit, NULL, run, peer);
}

/* Transfer the completed value into a matching destination before retiring the task. */
static inline bool wove_owned_join(WoveOwnedTask *job, wvrt_exchange_adapter receive, void *peer) {
	WoveCollection collection = {receive, peer, false};
	wove_task_join(&job->task, &collection);
	return collection.collected;
}

/* Dropping a join right drains its single operation and releases all results. */
static inline void wove_owned_drop(WoveOwnedTask *job) {
	wove_task_join(&job->task, NULL);
}

/* The Wove bridge gives these groups a distinct owned type from scalar collections. */
static inline WoveCompletions *wove_owned_group(WovePool *pool) {
	return wove_completions_new(pool);
}

/* Abandonment retires every task through its bound operation. */
static inline void wove_owned_group_drop(WoveCompletions *group) {
	wove_completions_drop(group);
}

/* A refused membership consumes the permit and restores the original record. */
static inline bool wove_owned_submit(WoveCompletions *group, WovePool *permit,
		wvrt_exchange_adapter run, void *peer) {
	return wove_owned_publish(permit, group, run, peer) != NULL;
}

/* Return a join right from this collection only. */
static inline WoveOwnedTask *wove_owned_take(WoveCompletions *group) {
	return (WoveOwnedTask *)wove_task_take(group);
}

/* Observe readiness without removing the oldest completion. */
static inline bool wove_owned_ready(WoveCompletions *group) {
	return wove_completions_ready(group);
}

/* Include waiting, running and completed tasks. */
static inline uint32_t wove_owned_count(WoveCompletions *group) {
	return wove_completions_count(group);
}

#endif
