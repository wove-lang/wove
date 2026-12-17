// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <errno.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "ledger.h"

enum scenario {
	collect, discard, joined, pack_frame, pack_storage, receipt_frame, start, joined_start,
	queue_collect, queue_discard, queue_join, queue_discard_join, try_collect, try_grow, try_ready, try_first, try_box,
	try_backing, try_frame, try_thread, tile_collect, tile_thread,
	pool_collect, pool_discard, pool_retired, pool_box, pool_backing, pool_frame,
	fifo_collect, fifo_discard
};
#if defined(RECORD_FIFO_TEST)
static enum scenario mode = fifo_collect;
#elif defined(RECORD_POOL_TEST)
static enum scenario mode = pool_collect;
#elif defined(RECORD_QUEUE_TEST)
static enum scenario mode = queue_collect;
#elif defined(RECORD_TRY_SPAWN_TEST)
static enum scenario mode = try_collect;
#elif defined(TILE_TRY_SPAWN_TEST)
static enum scenario mode = tile_collect;
#else
static enum scenario mode = collect;
#endif
static const char *const scenarios[] = {
	"collect", "discard", "joined", "pack-frame", "pack-storage", "receipt-frame", "start", "joined-start",
	"queue-collect", "queue-discard", "queue-join", "queue-discard-join", "try-collect", "try-grow", "try-ready", "try-first", "try-box",
	"try-backing", "try-frame", "try-thread", "tile-collect", "tile-thread",
	"pool-collect", "pool-discard", "pool-retired", "pool-box", "pool-backing", "pool-frame",
	"fifo-collect", "fifo-discard"
};
static atomic_bool fault;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static void *allocations[64];
static size_t acquired;
static size_t released;
static bool active;
static _Thread_local int until_malloc_failure;
static _Thread_local int until_calloc_failure;
static atomic_uint results;
static atomic_uint joins;
static atomic_uint creates;

// Keep fixture assertions enabled with release flags.
static void require(bool condition) {
	if (!condition) { abort(); }
}

// Begin after the host adapter has already packed argv.
int32_t begin(void) {
	active = true;
	if (mode >= fifo_collect) { return mode == fifo_discard; }
	// The retired-pool path isolates pre-admission failures from other live locals.
	if (mode >= pool_collect) {
		if (mode >= pool_retired) { return 2; }
		return mode == pool_discard;
	}
	if (mode >= try_collect) { return mode != try_collect && mode != tile_collect; }
	if (mode == discard || mode == queue_discard || mode == queue_discard_join) { return 1; }
	return mode == joined || mode == joined_start ? 2 : 0;
}

// Arm only the coordinator. No concurrent handler can consume the injected fault.
void before_spawn(void) {
	switch (mode) {
	case pack_frame: case pool_frame: case try_grow: until_calloc_failure = 1; break;
	case pack_storage: case pool_backing: case try_ready: until_calloc_failure = 2; break;
	case try_first: until_calloc_failure = 4; break;
	case try_frame: until_calloc_failure = 3; break;
	case try_backing: until_calloc_failure = 5; break;
	case receipt_frame: case pool_box: case try_box: until_malloc_failure = 1; break;
	default: break;
	}
}

// Count both worker and explicitly recovered local executions.
void before_result(void) {
	atomic_fetch_add_explicit(&results, 1, memory_order_relaxed);
}

// Track all live blocks from the runtime and library adapters together.
static void *track(void *pointer) {
	if (pointer == NULL || !active) { return pointer; }
	require(pthread_mutex_lock(&lock) == 0);
	// Find the matching ledger slot while holding the lock.
	for (size_t index = 0; index < sizeof allocations / sizeof allocations[0]; ++index) {
		// Update the balance only for the selected address.
		if (allocations[index] == NULL) {
			allocations[index] = pointer;
			++acquired;
			require(pthread_mutex_unlock(&lock) == 0);
			return pointer;
		}
	}
	abort();
}

// Reject a selected descriptor allocation.
void *fixture_worker_malloc(size_t size) {
	if (until_malloc_failure > 0 && --until_malloc_failure == 0) { atomic_store(&fault, true); return NULL; }
	return track(malloc(size));
}

// Reject a selected backing allocation.
void *fixture_worker_calloc(size_t count, size_t size) {
	if (until_calloc_failure > 0 && --until_calloc_failure == 0) { atomic_store(&fault, true); return NULL; }
	return track(calloc(count, size));
}

// Retire each live address before releasing it.
void fixture_worker_free(void *pointer) {
	// Host argv allocations predate the observed scope.
	if (pointer != NULL && active) {
		require(pthread_mutex_lock(&lock) == 0);
		// Find the matching ledger slot while holding the lock.
		for (size_t index = 0; index < sizeof allocations / sizeof allocations[0]; ++index) {
			// Update the balance only for the selected address.
			if (allocations[index] == pointer) {
				allocations[index] = NULL;
				++released;
				break;
			}
		}
		require(pthread_mutex_unlock(&lock) == 0);
	}
	free(pointer);
}

// Fail one specific launch before creating a thread.
int fixture_worker_create(pthread_t *thread, const pthread_attr_t *attr,
	void *(*run)(void *), void *argument) {
	unsigned index = 1 + atomic_fetch_add_explicit(&creates, 1, memory_order_relaxed);
	// A refusal must leave earlier launches unaffected.
	if (mode == start || mode == joined_start ||
		(mode == try_thread && index == 3) || (mode == tile_thread && index == 2)) { atomic_store(&fault, true); return EAGAIN; }
	return pthread_create(thread, attr, run, argument);
}

// Every accepted launch must be joined, even when the owner is abandoned.
int fixture_worker_join(pthread_t thread, void **result) {
	int status = pthread_join(thread, result);
	// Report a failed second join only after actually retiring the native thread.
	if (status == 0 && atomic_fetch_add(&joins, 1) == 1 &&
		(mode == queue_join || mode == queue_discard_join)) {
		atomic_store(&fault, true);
		return EINVAL;
	}
	return status;
}

// Only the transfer adapter may report the terminal join fault. Ordinary aborts remain failures.
_Noreturn void fixture_transfer_abort(void) {
	require(mode == queue_join || mode == queue_discard_join);
	require(atomic_load(&fault) && atomic_load(&joins) == 2 && atomic_load(&creates) == 3);
	_Exit(93);
}

// Check observable lifetimes without prescribing how many blocks a frame requires.
static void check_ownership(void) {
	require(active && acquired > 0 && released == acquired);
	unsigned completed = atomic_load(&results);
	unsigned joined_count = atomic_load(&joins);
	unsigned create_count = atomic_load(&creates);
	bool failed = (mode >= pack_frame && mode <= joined_start) ||
		(mode >= try_grow && mode <= try_thread) || mode == tile_thread ||
		(mode >= pool_box && mode <= pool_frame);
	require(atomic_load(&fault) == failed);
	bool refused = mode == start || mode == joined_start || mode == try_thread || mode == tile_thread;
	require(create_count == joined_count + (unsigned)refused);
	// A pool permit retains its service even after the pool owner leaves scope.
	if (mode >= fifo_collect) {
		require(completed == (mode == fifo_collect ? 4u : 2u) && joined_count == 1);
	} else if (mode >= pool_collect) {
		unsigned jobs = mode < pool_retired ? 3u : 1u;
		require(completed == jobs && joined_count == jobs);
	} else if (mode >= tile_collect) {
		require(completed == 0 && joined_count == (failed ? 1u : 2u));
	} else if (mode >= try_collect) {
		require(completed == 3 && joined_count == (failed ? 2u : 3u));
	} else if (mode >= queue_collect) {
		require(completed == 3 && joined_count == 3);
	} else {
		require(completed == 1 && joined_count == (failed ? 0u : 1u));
	}
}

#undef main
int wove_test_main(int argc, char **argv);

// Select the fault before handing an empty argument vector to Wove.
int main(int argc, char **argv) {
	require(argc == 1 || argc == 2);
	// Extra arguments select one named test scenario.
	if (argc == 2) {
		size_t index = 0;
		while (index < sizeof scenarios / sizeof scenarios[0] && strcmp(argv[1], scenarios[index]) != 0) { ++index; }
		require(index < sizeof scenarios / sizeof scenarios[0]);
		mode = (enum scenario)index;
	}
	require(atexit(check_ownership) == 0);
	// The harness consumes the mode and the Wove fixture receives an empty user argv.
	return wove_test_main(1, argv);
}
