/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */

#ifndef WOVE_WORKER_READY_FIXTURE_H
#define WOVE_WORKER_READY_FIXTURE_H

static pthread_mutex_t ready_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t ready_changed = PTHREAD_COND_INITIALIZER;
static unsigned ready_entered, ready_open, ready_waiting;
static pthread_t ready_coordinator;

/* Gate handler return independently of pool publication, without sleeping or polling PIDs. */
static wvrt_array *ready_handle(wvrt_array *job) {
	uint8_t id = *(uint8_t *)job->wvrt_items;
	require(!pthread_equal(ready_coordinator, pthread_self()));
	require(pthread_mutex_lock(&ready_lock) == 0);
	ready_entered |= 1u << id;
	require(pthread_cond_broadcast(&ready_changed) == 0);
	/* Each owned job has an independent fixture gate. */
	while (!(ready_open & (1u << id))) {
		require(pthread_cond_wait(&ready_changed, &ready_lock) == 0);
	}
	require(pthread_mutex_unlock(&ready_lock) == 0);
	wvrt_array_drop(job);
	wvrt_array *result = wvrt_array_new_u8_at_span(1, 0, 0, 0);
	*(uint8_t *)result->wvrt_items = id;
	result->wvrt_drop_element = drop_result;
	return result;
}

/* Open only the selected fixture gate; the worker pool publishes its own completion. */
static void ready_release(unsigned mask) {
	require(pthread_mutex_lock(&ready_lock) == 0);
	ready_open |= mask;
	require(pthread_cond_broadcast(&ready_changed) == 0);
	require(pthread_mutex_unlock(&ready_lock) == 0);
}

/* Wait until every named job or native observer has reached its fixture-owned boundary. */
static void ready_wait_mask(unsigned mask, bool observers) {
	require(pthread_mutex_lock(&ready_lock) == 0);
	/* The predicate is guarded by the same fixture mutex as each notification. */
	while (((observers ? ready_waiting : ready_entered) & mask) != mask) {
		require(pthread_cond_wait(&ready_changed, &ready_lock) == 0);
	}
	require(pthread_mutex_unlock(&ready_lock) == 0);
}

/* Submit through the fallible pooled path, retaining ordinary job/result drop accounting. */
static void ready_submit(WvrtWorkerPool *pool, wvrt_array *queue, uint8_t id) {
	WvrtWorkerPermit *permit = wvrt_worker_pool_reserve_wait(pool);
	require(permit != NULL);
	wvrt_array *job = new_job(id);
	require(wvrt_worker_try_spawn_on_at_span(queue, permit, ready_handle, NULL, job, 0, 0, 4, 61, 82));
}

/* Reuse one physical worker and preserve a completed receipt after pool-owner retirement. */
static void check_ready_one(void) {
	expected_jobs = expected_results = 2;
	ready_coordinator = pthread_self();
	ready_release((1u << 1) | (1u << 2));
	WvrtWorkerPool *pool = wvrt_worker_pool_open_lazy(1, 1);
	wvrt_array *queue = wvrt_worker_queue_at_span(4, 61, 82);
	require(pool != NULL && !wvrt_worker_queue_has_ready_at_span(NULL, queue, 4, 61, 82));
	require(wvrt_worker_queue_wait_ready_index_at_span(NULL, queue, 4, 61, 82) == -1);
	ready_submit(pool, queue, 1);
	require(wvrt_worker_queue_wait_ready_index_at_span(pool, queue, 4, 61, 82) == 0);
	wvrt_worker_receipt *identity = ((wvrt_worker_receipt **)queue->wvrt_items)[0];
	require(queue->wvrt_length == 1 && wvrt_worker_queue_has_ready_at_span(pool, queue, 4, 61, 82));
	require(wvrt_worker_queue_wait_ready_index_at_span(pool, queue, 4, 61, 82) == 0);
	wvrt_worker_receipt *receipt = wvrt_worker_queue_pop_ready_at_span(pool, queue, 4, 61, 82);
	require(receipt == identity && queue->wvrt_length == 0);
	collect(receipt, 1);
	ready_submit(pool, queue, 2);
	require(wvrt_worker_pool_close(pool));
	receipt = wvrt_worker_queue_pop_ready_at_span(pool, queue, 4, 61, 82);
	wvrt_worker_pool_drop(pool);
	wvrt_worker_queue_drop(queue);
	collect(receipt, 2);
	require(create_calls == 1 && join_calls == 1);
}

typedef struct {
	WvrtWorkerPool *pool;
	wvrt_array *queue;
	unsigned bit;
	int32_t index;
	atomic_bool returned;
} ReadyWait;

/* A later completion frees capacity while the oldest receipt remains pending and owned. */
static void check_ready_order(void) {
	expected_jobs = expected_results = 3;
	ready_coordinator = pthread_self();
	ready_release((1u << 2) | (1u << 3));
	WvrtWorkerPool *pool = wvrt_worker_pool_open_lazy(2, 2);
	wvrt_array *queue = wvrt_worker_queue_at_span(4, 61, 82);
	ready_submit(pool, queue, 1);
	ready_submit(pool, queue, 2);
	ready_wait_mask((1u << 1) | (1u << 2), false);
	wvrt_worker_receipt *oldest = ((wvrt_worker_receipt **)queue->wvrt_items)[0];
	require(wvrt_worker_queue_wait_ready_index_at_span(pool, queue, 4, 61, 82) == 1);
	collect(wvrt_worker_queue_pop_ready_at_span(pool, queue, 4, 61, 82), 2);
	require(queue->wvrt_length == 1 && ((wvrt_worker_receipt **)queue->wvrt_items)[0] == oldest);
	require(!wvrt_worker_queue_has_ready_at_span(pool, queue, 4, 61, 82));
	ready_submit(pool, queue, 3);
	collect(wvrt_worker_queue_pop_ready_at_span(pool, queue, 4, 61, 82), 3);
	ready_release(1u << 1);
	collect(wvrt_worker_queue_pop_ready_at_span(pool, queue, 4, 61, 82), 1);
	wvrt_worker_queue_drop(queue);
	require(wvrt_worker_pool_close(pool));
	wvrt_worker_pool_drop(pool);
	require(create_calls == 2 && join_calls == 2);
}

/* Observe one borrowed scope without taking or retiring its receipt. */
static void *ready_observe(void *opaque) {
	ReadyWait *scope = opaque;
	require(pthread_mutex_lock(&ready_lock) == 0);
	ready_waiting |= scope->bit;
	require(pthread_cond_broadcast(&ready_changed) == 0);
	require(pthread_mutex_unlock(&ready_lock) == 0);
	scope->index = wvrt_worker_queue_wait_ready_index_at_span(scope->pool, scope->queue, 4, 61, 82);
	atomic_store(&scope->returned, true);
	return NULL;
}

/* An unrelated completion cannot satisfy either blocked scope or steal its owned frame. */
static void check_ready_scopes(void) {
	expected_jobs = expected_results = 3;
	ready_coordinator = pthread_self();
	WvrtWorkerPool *pool = wvrt_worker_pool_open_lazy(3, 3);
	wvrt_array *one = wvrt_worker_queue_at_span(4, 61, 82);
	wvrt_array *two = wvrt_worker_queue_at_span(4, 61, 82);
	wvrt_array *outside = wvrt_worker_queue_at_span(4, 61, 82);
	ready_submit(pool, one, 1);
	ready_submit(pool, two, 2);
	ready_submit(pool, outside, 3);
	ready_wait_mask((1u << 1) | (1u << 2) | (1u << 3), false);
	ReadyWait first = {.pool = pool, .queue = one, .bit = 1u};
	ReadyWait second = {.pool = pool, .queue = two, .bit = 2u};
	atomic_init(&first.returned, false);
	atomic_init(&second.returned, false);
	pthread_t a, b;
	require(pthread_create(&a, NULL, ready_observe, &first) == 0);
	require(pthread_create(&b, NULL, ready_observe, &second) == 0);
	ready_wait_mask(3u, true);
	ready_release(1u << 3);
	collect(wvrt_worker_queue_pop_ready_at_span(pool, outside, 4, 61, 82), 3);
	require(!atomic_load(&first.returned) && !atomic_load(&second.returned));
	require(!wvrt_worker_queue_has_ready_at_span(pool, one, 4, 61, 82));
	require(!wvrt_worker_queue_has_ready_at_span(pool, two, 4, 61, 82));
	ready_release(1u << 1);
	require(pthread_join(a, NULL) == 0 && first.index == 0 && one->wvrt_length == 1);
	require(!atomic_load(&second.returned));
	collect(wvrt_worker_queue_pop_ready_at_span(pool, one, 4, 61, 82), 1);
	ready_release(1u << 2);
	require(pthread_join(b, NULL) == 0 && second.index == 0 && two->wvrt_length == 1);
	collect(wvrt_worker_queue_pop_ready_at_span(pool, two, 4, 61, 82), 2);
	wvrt_worker_queue_drop(one);
	wvrt_worker_queue_drop(two);
	wvrt_worker_queue_drop(outside);
	require(wvrt_worker_pool_close(pool));
	wvrt_worker_pool_drop(pool);
}

typedef struct { wvrt_array *owner; } ReadyOwned;

/* Unpack the same owning record ABI that generated Wove worker adapters use. */
static wvrt_array *ready_record(wvrt_array *box, int32_t file, uint32_t start, uint32_t end) {
	(void)file; (void)start; (void)end;
	ReadyOwned job;
	wvrt_worker_unpack(box, &job);
	return ready_handle(job.owner);
}

/* Successful record admission moves the nested owner into the normal generated-adapter ABI. */
static void check_ready_record(void) {
	expected_jobs = expected_results = 1;
	ready_coordinator = pthread_self();
	ready_release(1u << 1);
	WvrtWorkerPool *pool = wvrt_worker_pool_open_lazy(1, 1);
	wvrt_array *queue = wvrt_worker_queue_at_span(4, 61, 82);
	WvrtWorkerPermit *permit = wvrt_worker_pool_reserve_wait(pool);
	require(permit != NULL);
	ReadyOwned job = {new_job(1)};
	require(wvrt_worker_try_spawn_on_at_span(queue, permit, NULL, ready_record,
		&job, sizeof job, _Alignof(ReadyOwned), 4, 61, 82));
	job.owner = NULL;
	collect(wvrt_worker_queue_pop_ready_at_span(pool, queue, 4, 61, 82), 1);
	wvrt_worker_queue_drop(queue);
	require(wvrt_worker_pool_close(pool));
	wvrt_worker_pool_drop(pool);
}

/* A rejected pooled submit consumes its permit but preserves the caller's owning job for cleanup. */
static void check_ready_failure(const char *mode) {
	expected_jobs = 2;
	expected_results = 1;
	ready_coordinator = pthread_self();
	ready_release(1u << 2);
	WvrtWorkerPool *pool = wvrt_worker_pool_open_lazy(1, 1);
	wvrt_array *queue = wvrt_worker_queue_at_span(4, 61, 82);
	bool grow = strcmp(mode, "ready-fail-queue") == 0;
	bool missing = strcmp(mode, "ready-fail-permit") == 0;
	if (!grow) { wvrt_array_reserve_at_span(queue, 1, 4, 61, 82); }
	WvrtWorkerPermit *permit = missing ? NULL : wvrt_worker_pool_reserve_wait(pool);
	require(missing || permit != NULL);
	ReadyOwned job = {new_job(1)};
	wvrt_array *identity = job.owner;
	/* Every injection names the exact next owned allocation, after native worker startup. */
	if (strcmp(mode, "ready-fail-frame") == 0) { fail_malloc = true; }
	else if (strcmp(mode, "ready-fail-box") == 0) { fail_malloc_after = 2; }
	else if (!missing) { atomic_store(&fail_calloc_call, atomic_load(&calloc_calls) + 1); }
	require(!wvrt_worker_try_spawn_on_at_span(queue, permit, NULL, ready_record,
		&job, sizeof job, _Alignof(ReadyOwned), 4, 61, 82));
	require(missing || atomic_load(&allocation_failure_fired));
	fail_malloc = false;
	fail_malloc_after = 0;
	atomic_store(&fail_calloc_call, 0);
	require(queue->wvrt_length == 0 && job.owner == identity && *(uint8_t *)identity->wvrt_items == 1);
	wvrt_array_drop(job.owner);
	ready_submit(pool, queue, 2);
	collect(wvrt_worker_queue_pop_ready_at_span(pool, queue, 4, 61, 82), 2);
	require(wvrt_worker_pool_close(pool));
	wvrt_worker_pool_drop(pool);
	wvrt_worker_queue_drop(queue);
	require(create_calls == 1 && join_calls == 1);
}

static wvrt_array *ready_trap_queue;
static WvrtWorkerPool *ready_trap_pools[2];

/* Invalid observation has not collected anything; the fixture still owns and drains every frame. */
static void ready_trap_cleanup(void) {
	wvrt_worker_queue_drop(ready_trap_queue);
	wvrt_worker_pool_drop(ready_trap_pools[0]);
	wvrt_worker_pool_drop(ready_trap_pools[1]);
}

/* Keep old mixed-queue joins legal while rejecting new waits on incompatible publication CVs. */
static void check_ready_invalid(const char *mode) {
	ready_coordinator = pthread_self();
	ready_release((1u << 1) | (1u << 2));
	ready_trap_queue = wvrt_worker_queue_at_span(4, 61, 82);
	require(atexit(ready_trap_cleanup) == 0);
	/* Empty blocking take is an error; its read-only empty query remains false. */
	if (strcmp(mode, "ready-empty-take") == 0) {
		require(!wvrt_worker_queue_has_ready_at_span(NULL, ready_trap_queue, 4, 61, 82));
		(void)wvrt_worker_queue_pop_ready_at_span(NULL, ready_trap_queue, 4, 61, 82);
		abort();
	}
	expected_jobs = expected_results = 2;
	ready_trap_pools[0] = wvrt_worker_pool_open_lazy(1, 1);
	ready_submit(ready_trap_pools[0], ready_trap_queue, 1);
	/* Dedicated receipts have no pool CV and cannot participate in its ready wait. */
	if (strcmp(mode, "ready-dedicated") == 0) {
		wvrt_worker_receipt *receipt = wvrt_worker_spawn_at_span(ready_handle, new_job(2), 4, 61, 82);
		wvrt_worker_queue_push_at_span(&ready_trap_queue, receipt, 4, 61, 82);
	} else {
		require(strcmp(mode, "ready-mixed") == 0);
		ready_trap_pools[1] = wvrt_worker_pool_open_lazy(1, 1);
		ready_submit(ready_trap_pools[1], ready_trap_queue, 2);
	}
	(void)wvrt_worker_queue_has_ready_at_span(ready_trap_pools[0], ready_trap_queue, 4, 61, 82);
	abort();
}

#endif
