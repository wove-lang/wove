/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#ifndef WOVE_POOL_SCHEDULER_H
#define WOVE_POOL_SCHEDULER_H

#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

typedef struct WovePool WovePool;
typedef struct WoveTask WoveTask;
typedef struct WoveService WoveService;
typedef struct WoveCompletions WoveCompletions;

struct WoveService {
	pthread_t id;
	WoveService *next;
};

/* One immutable pair per layout. Finishing consumes the frame, even without a destination. */
typedef struct {
	void (*invoke)(WoveTask *);
	void (*finish)(WoveTask *, void *);
} WoveTaskOps;

struct WoveTask {
	WovePool *pool;
	const WoveTaskOps *ops;
	WoveTask *next;
	WoveCompletions *group;
	bool done;
};

struct WoveCompletions {
	WovePool *pool;
	WoveTask *first, *last;
	uint32_t count;
};

struct WovePool {
	pthread_mutex_t lock;
	pthread_cond_t available, changed;
	WoveService *services;
	WoveTask *first, *last;
	uint32_t limit, capacity, started, busy, waiting, reserved;
	size_t owners;
	bool closed, stopping;
};

/* Synchronization failures leave no safe way to recover ownership. */
static inline void wove_pool_check(int error) {
	if (error) abort();
}

/* Protect join rights and the final reference across cancellation points. */
static inline int wove_pool_protect(void) {
	int previous;
	wove_pool_check(pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, &previous));
	return previous;
}

/* A callback that exits its service thread would leave a permanently pending receipt. */
static inline void wove_pool_abandoned(void *unused) {
	(void)unused;
	abort();
}

/* Invoke without holding the scheduler lock, then restore the service cancellation policy. */
static inline void wove_pool_execute(WoveTask *job) {
	pthread_cleanup_push(wove_pool_abandoned, NULL);
	job->ops->invoke(job);
	(void)wove_pool_protect();
	pthread_cleanup_pop(0);
}

/* Both the pending FIFO and each completed FIFO use the same intrusive link. */
static inline void wove_pool_append(WoveTask **first, WoveTask **last, WoveTask *job) {
	job->next = NULL;
	if (*last) (*last)->next = job;
	else *first = job;
	*last = job;
}

/* Remove the front under the pool lock before transferring ownership. */
static inline WoveTask *wove_pool_take(WoveTask **first, WoveTask **last) {
	WoveTask *job = *first;
	*first = job->next;
	if (!*first) *last = NULL;
	job->next = NULL;
	return job;
}

/* Return waiting capacity at dequeue and publish completion only after the last result write. */
static inline void *wove_pool_service(void *argument) {
	WovePool *pool = argument;
	(void)wove_pool_protect();
	wove_pool_check(pthread_mutex_lock(&pool->lock));
	/* Closing drains accepted work before any idle service retires. */
	for (;;) {
		/* Wait on the predicate even after unrelated or spurious wakeups. */
		while (!pool->first && !pool->stopping) {
			wove_pool_check(pthread_cond_wait(&pool->available, &pool->lock));
		}
		if (!pool->first) break;
		WoveTask *job = wove_pool_take(&pool->first, &pool->last);
		--pool->waiting;
		++pool->busy;
		wove_pool_check(pthread_cond_broadcast(&pool->changed));
		wove_pool_check(pthread_mutex_unlock(&pool->lock));
		wove_pool_execute(job);
		wove_pool_check(pthread_mutex_lock(&pool->lock));
		--pool->busy;
		job->done = true;
		WoveCompletions *group = job->group;
		if (group) wove_pool_append(&group->first, &group->last, job);
		wove_pool_check(pthread_cond_broadcast(&pool->changed));
	}
	wove_pool_check(pthread_mutex_unlock(&pool->lock));
	return NULL;
}

/* Allocate one native ID only when there is actual demand for a new worker. */
static inline bool wove_pool_start(WovePool *pool) {
	WoveService *service = malloc(sizeof *service);
	if (!service) return false;
	/* Nothing is published until creation succeeds. */
	if (pthread_create(&service->id, NULL, wove_pool_service, pool)) {
		free(service);
		return false;
	}
	service->next = pool->services;
	pool->services = service;
	++pool->started;
	return true;
}

/* Detach the join list exactly once. The caller retains a reference until all joins return. */
static inline void wove_pool_unlock(WovePool *pool) {
	WoveService *services = NULL;
	/* A permit can still publish its job after the owner has left scope. */
	if (pool->closed && !pool->reserved && !pool->stopping) {
		pool->stopping = true;
		services = pool->services;
		pool->services = NULL;
		wove_pool_check(pthread_cond_broadcast(&pool->available));
	}
	wove_pool_check(pthread_mutex_unlock(&pool->lock));
	/* Never hold the mutex needed by the last returning service. */
	while (services) {
		WoveService *next = services->next;
		wove_pool_check(pthread_join(services->id, NULL));
		free(services);
		services = next;
	}
}

/* Owners, permits, receipts and completion sets independently keep synchronization alive. */
static inline void wove_pool_release(WovePool *pool) {
	wove_pool_check(pthread_mutex_lock(&pool->lock));
	bool last = --pool->owners == 0;
	wove_pool_check(pthread_mutex_unlock(&pool->lock));
	/* The joining owner has already retired every service. */
	if (last) {
		wove_pool_check(pthread_cond_destroy(&pool->changed));
		wove_pool_check(pthread_cond_destroy(&pool->available));
		wove_pool_check(pthread_mutex_destroy(&pool->lock));
		free(pool);
	}
}

/* Explicit close is retryable. Dropping the owner always stops further admission. */
static inline bool wove_pool_close(WovePool *pool, bool drop) {
	int previous = wove_pool_protect();
	wove_pool_check(pthread_mutex_lock(&pool->lock));
	bool clear = !pool->reserved;
	/* A failed explicit close leaves admission unchanged. */
	if (clear || drop) {
		pool->closed = true;
		wove_pool_check(pthread_cond_broadcast(&pool->changed));
	}
	wove_pool_unlock(pool);
	if (drop) wove_pool_release(pool);
	wove_pool_check(pthread_setcancelstate(previous, NULL));
	return clear;
}

/* Retire the submission owner independently of outstanding receipts. */
static inline void wove_pool_drop(WovePool *pool) {
	(void)wove_pool_close(pool, true);
}

/* Open an empty scheduler or fully provision it before publishing the owner. */
static inline WovePool *wove_pool_open(uint32_t limit, uint32_t capacity, bool eager) {
	if (!limit || !capacity) return NULL;
	WovePool *pool = calloc(1, sizeof *pool);
	if (!pool) return NULL;
	if (pthread_mutex_init(&pool->lock, NULL)) goto storage;
	if (pthread_cond_init(&pool->available, NULL)) goto mutex;
	if (pthread_cond_init(&pool->changed, NULL)) goto available;
	pool->limit = limit;
	pool->capacity = capacity;
	pool->owners = 1;
	/* Roll back a partially started eager team using ordinary shutdown. */
	while (eager && pool->started < limit) {
		/* The service loop cannot receive work before the owner is published. */
		if (!wove_pool_start(pool)) {
			wove_pool_drop(pool);
			return NULL;
		}
	}
	return pool;
available:
	wove_pool_check(pthread_cond_destroy(&pool->available));
mutex:
	wove_pool_check(pthread_mutex_destroy(&pool->lock));
storage:
	free(pool);
	return NULL;
}

/* Do not block when every slot is held by a permit that the caller may need to resolve. */
static inline WovePool *wove_pool_reserve(WovePool *pool, bool wait) {
	int previous = wove_pool_protect();
	wove_pool_check(pthread_mutex_lock(&pool->lock));
	/* Only dequeue can independently restore capacity for a lone coordinator. */
	while (wait && !pool->closed && pool->waiting && pool->reserved == pool->capacity - pool->waiting) {
		wove_pool_check(pthread_cond_wait(&pool->changed, &pool->lock));
	}
	WovePool *permit = NULL;
	/* Grow by at most one service per admission and retain existing workers on failure. */
	if (!pool->closed && pool->owners != SIZE_MAX && pool->reserved < pool->capacity - pool->waiting) {
		if (pool->started < pool->limit && pool->started - pool->busy <= pool->waiting + pool->reserved)
			(void)wove_pool_start(pool);
		/* Never promise a waiting slot without a live consumer. */
		if (pool->started) {
			++pool->reserved;
			++pool->owners;
			permit = pool;
		}
	}
	wove_pool_check(pthread_mutex_unlock(&pool->lock));
	wove_pool_check(pthread_setcancelstate(previous, NULL));
	return permit;
}

/* Return the unused slot and finish a deferred shutdown when necessary. */
static inline void wove_permit_drop(WovePool *permit) {
	int previous = wove_pool_protect();
	wove_pool_check(pthread_mutex_lock(&permit->lock));
	--permit->reserved;
	wove_pool_check(pthread_cond_broadcast(&permit->changed));
	wove_pool_unlock(permit);
	wove_pool_release(permit);
	wove_pool_check(pthread_setcancelstate(previous, NULL));
}

#endif
