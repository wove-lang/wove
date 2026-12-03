// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include "wove_runtime.h"
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <errno.h>

typedef struct { wvrt_array *job; } Result;
WVRT_DECLARE_OWNED_SLOT(Result, ResultSlot);
static atomic_int allocations;
static atomic_uint dropped;
static atomic_uint started;
static atomic_uint finished;
static atomic_uint created;
static pthread_t caller;
static _Thread_local int fail_malloc;
static _Thread_local int fail_calloc;
static int fail_create;
static bool fail_result;
static bool active;
static WvrtWorkerPool *pool;
static const unsigned context = 1747;

// Keep the assertion enabled in every native profile.
static void require(bool value) { if (!value) { abort(); } }

// Account for every runtime allocation, optionally failing one calling-thread allocation.
void *fixture_worker_malloc(size_t size) {
	if (fail_malloc > 0 && --fail_malloc == 0) { return NULL; }
	void *value = malloc(size);
	if (value != NULL) { atomic_fetch_add(&allocations, 1); }
	return value;
}

// Fail descriptor/backing allocations independently of frames and transport boxes.
void *fixture_worker_calloc(size_t count, size_t size) {
	if (fail_calloc > 0 && --fail_calloc == 0) { return NULL; }
	void *value = calloc(count, size);
	if (value != NULL) { atomic_fetch_add(&allocations, 1); }
	return value;
}

// Balance every successful runtime allocation, including worker-side boxes.
void fixture_worker_free(void *value) {
	if (value != NULL) { atomic_fetch_sub(&allocations, 1); }
	free(value);
}

// Observe actual native workers and expose startup failure without a serial fallback.
int fixture_worker_create(pthread_t *thread, const pthread_attr_t *attr, void *(*run)(void *), void *arg) {
	unsigned count = 1 + atomic_fetch_add(&created, 1);
	if (fail_create > 0 && count == (unsigned)fail_create) { return EAGAIN; }
	return pthread_create(thread, attr, run, arg);
}

// Count physical joins independently of logical job retirement.
int fixture_worker_join(pthread_t thread, void **result) { return pthread_join(thread, result); }

// Drop one transferred array row without assuming any generated symbol or representation.
static void drop_row(void *value) { wvrt_array_drop(*(wvrt_array **)value); }

// Each original job must release its unique scalar backing exactly once.
static void drop_job(void *value) { (void)value; atomic_fetch_add(&dropped, 1); }

// Release the array descriptor transferred into one owning result record.
static void drop_result(void *value) { wvrt_array_drop(((Result *)value)->job); }

// A result slot remains the sole owner until collection or prefix cleanup consumes it.
static void drop_slot(void *value) {
	ResultSlot *slot = value;
	if (slot->wvrt_live) { drop_result(&slot->wvrt_value); slot->wvrt_live = false; }
}

// Retain the exact shared address through a real worker and report a failed result box nontrapping.
static wvrt_array *handle(const void *shared, wvrt_array *job, int32_t file, uint32_t start, uint32_t end) {
	(void)file; (void)start; (void)end;
	require(shared == &context && *(const unsigned *)shared == 1747);
	require(!pthread_equal(caller, pthread_self()));
	atomic_fetch_add(&started, 1);
	if (fail_result && *(const uint32_t *)job->wvrt_items == 4) { fail_malloc = 1; }
	Result result = {job};
	wvrt_array *boxed = WVRT_WORKER_TRY_PACK(Result, result, drop_result);
	atomic_fetch_add(&finished, 1);
	return boxed;
}

// Check before pool cleanup, so cleanup cannot hide an undrained borrowed-context reader.
static void check_exit(void) {
	if (!active) { return; }
	require(atomic_load(&started) == atomic_load(&finished));
	require(atomic_load(&dropped) == 9);
	require(context == 1747);
	wvrt_worker_pool_drop(pool);
	require(atomic_load(&allocations) == 0);
}

// Sweep coordinator allocation sites, startup failure and worker result boxing through the same map API.
int main(int argc, char **argv) {
	caller = pthread_self();
	pool = wvrt_worker_pool_open_lazy(2, 1);
	require(pool != NULL);
	wvrt_worker_map_layout rows = WVRT_WORKER_MAP_ARRAY_LAYOUT;
	wvrt_array *none = wvrt_array_new_at_span(0, sizeof(wvrt_array *), _Alignof(wvrt_array *), 0, 0, 0);
	wvrt_array *empty = wvrt_worker_map_on_at_span(pool, &context, handle, none, rows, rows, 0, 17, 47);
	require(empty->wvrt_length == 0 && atomic_load(&created) == 0 && atomic_load(&started) == 0);
	wvrt_array_drop(empty);
	wvrt_array *jobs = wvrt_array_new_at_span(9, sizeof(wvrt_array *), _Alignof(wvrt_array *), 0, 0, 0);
	jobs->wvrt_drop_element = drop_row;
	// Prepare owned inputs before arming an isolated failure in the blocking operation.
	for (uint32_t index = 0; index < 9; ++index) {
		wvrt_array *job = wvrt_array_new_at_span(1, sizeof(uint32_t), _Alignof(uint32_t), 0, 0, 0);
		job->wvrt_drop_element = drop_job;
		*(uint32_t *)job->wvrt_items = index;
		((wvrt_array **)jobs->wvrt_items)[index] = job;
	}
	atexit(check_exit);
	active = true;
	if (argc > 2 && argv[1][0] == 'm') { fail_malloc = atoi(argv[2]); }
	if (argc > 2 && argv[1][0] == 'c') { fail_calloc = atoi(argv[2]); }
	if (argc > 1 && argv[1][0] == 't') { fail_create = 1; }
	if (argc > 1 && argv[1][0] == 'r') { fail_result = true; }
	// A missing later input still requires every earlier admitted reader to drain.
	if (argc > 1 && argv[1][0] == 'v') {
		wvrt_array_drop(((wvrt_array **)jobs->wvrt_items)[4]);
		((wvrt_array **)jobs->wvrt_items)[4] = NULL;
	}
	wvrt_worker_map_layout input = WVRT_WORKER_MAP_ARRAY_LAYOUT;
	wvrt_worker_map_layout output = WVRT_WORKER_MAP_OWNED_LAYOUT(ResultSlot, drop_slot, Result, drop_result);
	wvrt_array *results = wvrt_worker_map_on_at_span(pool, &context, handle, jobs, input, output, 0, 1747, 1750);
	require(results->wvrt_length == 9);
	wvrt_array_drop(results);
	return 0;
}
