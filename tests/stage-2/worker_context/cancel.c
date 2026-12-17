// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include "wove_runtime.h"
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>

typedef struct { unsigned cookie; pthread_t caller; } Context;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t changed = PTHREAD_COND_INITIALIZER;
static bool ready;
static bool released;
static atomic_uint completed;
static atomic_uint dropped;
static atomic_bool context_cleaned;
static WvrtWorkerPool *pool;

// Keep lifecycle assertions active at every optimization level.
static void require(bool value) { if (!value) { abort(); } }

// Each original job releases its scalar backing exactly once.
static void drop_value(void *value) { (void)value; atomic_fetch_add(&dropped, 1); }

// Each row owns its complete job descriptor until transferred or collected.
static void drop_row(void *value) { wvrt_array_drop(*(wvrt_array **)value); }

// Build actual demand independently of the pool's one-worker limit.
static wvrt_array *jobs(void) {
	wvrt_array *batch = wvrt_array_new_at_span(9, sizeof(wvrt_array *), _Alignof(wvrt_array *), 0, 0, 0);
	batch->wvrt_drop_element = drop_row;
	// No job shares its transferred owner with another job or the context.
	for (uint32_t index = 0; index < 9; ++index) {
		wvrt_array *job = wvrt_array_new_at_span(1, sizeof(uint32_t), _Alignof(uint32_t), 0, 0, 0);
		job->wvrt_drop_element = drop_value;
		((wvrt_array **)batch->wvrt_items)[index] = job;
	}
	return batch;
}

// Hold an actual worker until cancellation is pending on its blocked submitting thread.
static wvrt_array *handle(const void *opaque, wvrt_array *job, int32_t file, uint32_t start, uint32_t end) {
	(void)file; (void)start; (void)end;
	const Context *context = opaque;
	require(context->cookie == 1747 && !pthread_equal(context->caller, pthread_self()));
	require(!atomic_load(&context_cleaned));
	require(pthread_mutex_lock(&lock) == 0);
	ready = true;
	require(pthread_cond_broadcast(&changed) == 0);
	// The producer cannot expose its stack context to cancellation while any job is waiting here.
	while (!released) { require(pthread_cond_wait(&changed, &lock) == 0); }
	require(pthread_mutex_unlock(&lock) == 0);
	require(context->cookie == 1747 && !atomic_load(&context_cleaned));
	atomic_fetch_add(&completed, 1);
	return job;
}

// User cleanup runs only after every context reader and every delivered owner has drained.
static void context_cleanup(void *opaque) {
	Context *context = opaque;
	require(atomic_load(&completed) == 9 && atomic_load(&dropped) == 9);
	context->cookie = 0;
	atomic_store(&context_cleaned, true);
}

// Keep the borrowed stack object valid until the runtime's deferred cancellation delivery.
static void *submit(void *unused) {
	(void)unused;
	Context context = {1747, pthread_self()};
	pthread_cleanup_push(context_cleanup, &context);
	wvrt_worker_map_layout rows = WVRT_WORKER_MAP_ARRAY_LAYOUT;
	wvrt_array *result = wvrt_worker_map_on_at_span(pool, &context, handle, jobs(), rows, rows, 0, 17, 47);
	wvrt_array_drop(result);
	pthread_cleanup_pop(1);
	return NULL;
}

// Request cancellation only after the actual worker has acquired the submitting thread's context.
int main(void) {
	pool = wvrt_worker_pool_open_lazy(1, 1);
	require(pool != NULL);
	pthread_t producer;
	require(pthread_create(&producer, NULL, submit, NULL) == 0);
	require(pthread_mutex_lock(&lock) == 0);
	// The host runner bounds this synchronization test with its ordinary per-case timeout.
	while (!ready) { require(pthread_cond_wait(&changed, &lock) == 0); }
	require(pthread_cancel(producer) == 0);
	released = true;
	require(pthread_cond_broadcast(&changed) == 0);
	require(pthread_mutex_unlock(&lock) == 0);
	void *status = NULL;
	require(pthread_join(producer, &status) == 0 && status == PTHREAD_CANCELED);
	require(atomic_load(&context_cleaned));
	require(wvrt_worker_pool_close(pool));
	wvrt_worker_pool_drop(pool);
	return 0;
}
