// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include "wove_runtime.h"
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>

typedef struct { uint32_t bias; pthread_t caller; } Context;
static atomic_uint called;
static atomic_bool wrong_thread;

// Release the exact descriptor retained in a job or result row.
static void drop_row(void *value) { wvrt_array_drop(*(wvrt_array **)value); }

// Mutate only the transferred job; the context remains read-only across each complete native call.
static wvrt_array *handle(const void *opaque, wvrt_array *job, int32_t file, uint32_t start, uint32_t end) {
	const Context *context = opaque;
	(void)file; (void)start; (void)end;
	if (pthread_equal(pthread_self(), context->caller)) { atomic_store(&wrong_thread, true); }
	*(uint32_t *)job->wvrt_items += context->bias;
	atomic_fetch_add(&called, 1);
	return job;
}

// Produce independent owned jobs in the same nested-array representation used by the emitter.
static wvrt_array *jobs(uint32_t count) {
	wvrt_array *batch = wvrt_array_new_at_span(count, sizeof(wvrt_array *), _Alignof(wvrt_array *), 0, 0, 0);
	batch->wvrt_drop_element = drop_row;
	// Each record-independent job has one scalar and one unique allocation owner.
	for (uint32_t index = 0; index < count; ++index) {
		wvrt_array *job = wvrt_array_new_at_span(1, sizeof(uint32_t), _Alignof(uint32_t), 0, 0, 0);
		*(uint32_t *)job->wvrt_items = index;
		((wvrt_array **)batch->wvrt_items)[index] = job;
	}
	return batch;
}

// Observe empty work, a real one-worker path, ordered collection and reuse with another context.
int main(void) {
	WvrtWorkerPool *pool = wvrt_worker_pool_open_lazy(1, 1);
	if (pool == NULL) { return 1; }
	wvrt_worker_map_layout rows = {sizeof(wvrt_array *), _Alignof(wvrt_array *), 0, 0, NULL, NULL, false};
	Context first = {10, pthread_self()};
	wvrt_array *empty = wvrt_worker_map_on_at_span(pool, &first, handle, jobs(0), rows, rows, 0, 11, 22);
	if (empty->wvrt_length || atomic_load(&called)) { return 2; }
	wvrt_array_drop(empty);
	// Reuse the same pool after each context has completed and every receipt has been retired.
	for (uint32_t pass = 0; pass < 2; ++pass) {
		Context context = {pass == 0 ? 10 : 30, pthread_self()};
		wvrt_array *result = wvrt_worker_map_on_at_span(pool, &context, handle, jobs(19), rows, rows, 0, 11, 22);
		if (result->wvrt_length != 19 || atomic_load(&called) != 19 * (pass + 1)) { return 3; }
		// Input ordering must be independent of native scheduling and pool reuse.
		for (uint32_t index = 0; index < result->wvrt_length; ++index) {
			wvrt_array *row = ((wvrt_array **)result->wvrt_items)[index];
			if (*(const uint32_t *)row->wvrt_items != index + context.bias) { return 4; }
		}
		wvrt_array_drop(result);
	}
	if (atomic_load(&wrong_thread) || !wvrt_worker_pool_close(pool)) { return 5; }
	wvrt_worker_pool_drop(pool);
	return 0;
}
