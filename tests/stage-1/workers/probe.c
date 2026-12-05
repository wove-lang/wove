// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include "probe.h"

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_t coordinator;
static void *allocations[256];
static unsigned acquired;
static unsigned released;
static bool active;
static atomic_uint calls;
static atomic_uint creates;
static atomic_uint joins;
static atomic_bool reject_next;

// Fail at the native invariant rather than continuing with a partial ledger.
static void require(bool condition) {
	if (!condition) { abort(); }
}

// Begin after the host adapter's argv allocations, before opening the pool.
void begin_probe(void) {
	coordinator = pthread_self();
	active = true;
}

// Prove that jobs1 uses the retained worker instead of calling the handler inline.
bool on_worker(void) {
	atomic_fetch_add_explicit(&calls, 1, memory_order_relaxed);
	return !pthread_equal(coordinator, pthread_self());
}

// Inspect lazy startup without starting or reserving any additional work.
uint32_t created(void) {
	return atomic_load_explicit(&creates, memory_order_relaxed);
}

// Track real allocations concurrently, without depending on private runtime layouts.
static void *track(void *pointer) {
	if (pointer == NULL || !active) { return pointer; }
	require(pthread_mutex_lock(&lock) == 0);
	// Each live pointer occupies one bounded fixture slot until its matching free.
	for (size_t index = 0; index < sizeof allocations / sizeof allocations[0]; ++index) {
		// Reuse a released ledger slot rather than bounding total allocation count.
		if (allocations[index] == NULL) {
			allocations[index] = pointer;
			++acquired;
			require(pthread_mutex_unlock(&lock) == 0);
			return pointer;
		}
	}
	abort();
}

// Fail exactly the next runtime frame allocation after the fixture owns its permit and job.
void reject_submission(void) {
	atomic_store(&reject_next, true);
}

// Allocate with the native allocator before recording the returned identity.
void *seed_worker_malloc(size_t size) {
	if (atomic_exchange(&reject_next, false)) { return NULL; }
	return track(malloc(size));
}

// Preserve calloc initialization while recording the resulting owner.
void *seed_worker_calloc(size_t count, size_t size) {
	return track(calloc(count, size));
}

// Remove only tracked identities; the host's earlier argv allocations are outside the ledger.
void seed_worker_free(void *pointer) {
	// Worker result drops and coordinator cleanup can release allocations concurrently.
	if (pointer != NULL && active) {
		require(pthread_mutex_lock(&lock) == 0);
		// A pointer is counted at most once before being returned to the native allocator.
		for (size_t index = 0; index < sizeof allocations / sizeof allocations[0]; ++index) {
			// Untracked allocations are freed normally without entering this count.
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

// Count actual native thread creation, including the first lazy reservation.
int seed_worker_create(pthread_t *thread, const pthread_attr_t *attributes,
	void *(*entry)(void *), void *argument) {
	atomic_fetch_add_explicit(&creates, 1, memory_order_relaxed);
	return pthread_create(thread, attributes, entry, argument);
}

// Record native joins only after the actual retained thread has terminated.
int seed_worker_join(pthread_t thread, void **result) {
	int status = pthread_join(thread, result);
	if (status == 0) { atomic_fetch_add_explicit(&joins, 1, memory_order_relaxed); }
	return status;
}

// All jobs and abandoned results must be retired before the owning helper returns.
bool finish_probe(bool wide) {
	unsigned count = created();
	return !atomic_load(&reject_next) && acquired > 0 && acquired == released
		&& atomic_load_explicit(&calls, memory_order_relaxed) == 6
		&& atomic_load_explicit(&joins, memory_order_relaxed) == count
		&& (wide ? count >= 1 && count <= 3 : count == 1);
}
