// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include "wove_pool.h"
#include <stdatomic.h>

enum { count = 9 };
typedef struct {
	unsigned cookie;
	pthread_t caller;
	unsigned *jobs[count];
} Context;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t changed = PTHREAD_COND_INITIALIZER;
static bool ready;
static bool released;
static atomic_uint completed;
static atomic_bool context_cleaned;
static WovePool *pool;

// Keep lifecycle assertions active at every optimization level.
static void require(bool value) { if (!value) abort(); }

// Block the only service thread until cancellation is pending on the producer.
static void handle(void *opaque, uint32_t index) {
	Context *context = opaque;
	require(context->cookie == 1747 && !pthread_equal(context->caller, pthread_self()));
	require(!atomic_load(&context_cleaned));
	require(pthread_mutex_lock(&lock) == 0);
	ready = true;
	require(pthread_cond_broadcast(&changed) == 0);
	// The host runner bounds this synchronization test with its ordinary per-case timeout.
	while (!released) { require(pthread_cond_wait(&changed, &lock) == 0); }
	require(pthread_mutex_unlock(&lock) == 0);
	require(context->cookie == 1747 && !atomic_load(&context_cleaned));
	require(index < count && context->jobs[index] && *context->jobs[index] == index);
	free(context->jobs[index]);
	context->jobs[index] = NULL;
	atomic_fetch_add(&completed, 1);
}

// Cancellation must not invalidate any borrowed storage until every owner is retired.
static void context_cleanup(void *opaque) {
	Context *context = opaque;
	require(atomic_load(&completed) == count);
	for (unsigned i = 0; i < count; ++i) require(!context->jobs[i]);
	context->cookie = 0;
	atomic_store(&context_cleaned, true);
}

// Keep the context on the producer's stack and force the single-slot refill path.
static void *submit(void *unused) {
	(void)unused;
	Context context = {.cookie = 1747, .caller = pthread_self()};
	// Independent allocations make duplicate consumption observable under sanitizers.
	for (unsigned i = 0; i < count; ++i) {
		context.jobs[i] = malloc(sizeof(unsigned));
		require(context.jobs[i] != NULL);
		*context.jobs[i] = i;
	}
	pthread_cleanup_push(context_cleanup, &context);
	require(wove_pool_dispatch(pool, 1, count, handle, &context) == count);
	pthread_testcancel();
	pthread_cleanup_pop(1);
	return NULL;
}

// Request cancellation only after the actual worker has acquired the submitting thread's context.
int main(void) {
	pool = wove_pool_open(1, 1, false);
	require(pool != NULL);
	pthread_t producer;
	require(pthread_create(&producer, NULL, submit, NULL) == 0);
	require(pthread_mutex_lock(&lock) == 0);
	while (!ready) { require(pthread_cond_wait(&changed, &lock) == 0); }
	require(pthread_cancel(producer) == 0);
	released = true;
	require(pthread_cond_broadcast(&changed) == 0);
	require(pthread_mutex_unlock(&lock) == 0);
	void *status = NULL;
	require(pthread_join(producer, &status) == 0 && status == PTHREAD_CANCELED);
	require(atomic_load(&context_cleaned));
	require(wove_pool_try_close(pool));
	wove_pool_drop(pool);
	return 0;
}
