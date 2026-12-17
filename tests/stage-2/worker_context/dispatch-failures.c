// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>

typedef enum { None, Window, Service, Start } Fault;
static Fault fault;
static atomic_int allocations;

// Fail exactly one requested operation and require the caller to observe consumption.
static int refuse(Fault operation) {
	if (fault != operation) return 0;
	fault = None;
	return 1;
}

// Observe the per-window allocation independently of lazy service setup.
static void *window(size_t count, size_t width) {
	void *value = refuse(Window) ? NULL : calloc(count, width);
	if (value) atomic_fetch_add(&allocations, 1);
	return value;
}

// Account for service storage even when thread creation fails.
static void *allocate_service(size_t size) {
	void *value = refuse(Service) ? NULL : malloc(size);
	if (value) atomic_fetch_add(&allocations, 1);
	return value;
}

// Every successful allocation must return through the same observer.
static void release(void *value) {
	if (value) atomic_fetch_sub(&allocations, 1);
	free(value);
}

// Preserve actual pthread execution on the retry path.
static int start(pthread_t *id, const pthread_attr_t *attr, void *(*run)(void *), void *data) {
	return refuse(Start) ? 1 : pthread_create(id, attr, run, data);
}

#define calloc window
#define malloc allocate_service
#define free release
#define pthread_create start
#include "wove_pool.h"
#undef pthread_create
#undef free
#undef malloc
#undef calloc

enum { jobs = 19 };
typedef struct {
	pthread_t caller;
	unsigned bias;
	unsigned rows[jobs];
} Context;
static Context *expected;

// Check exact identity and index even when service completion order differs.
static void apply(void *opaque, uint32_t index) {
	Context *context = opaque;
	if (context != expected || pthread_equal(context->caller, pthread_self()) || index >= jobs) abort();
	context->rows[index] += context->bias + index;
}

// A rejected batch retains every input and allows reuse with different contexts.
int main(int argc, char **argv) {
	if (argc != 2) return 1;
	WovePool *pool = wove_pool_open(2, 2, false);
	if (!pool) return 2;
	int baseline = atomic_load(&allocations);
	Context first = {.caller = pthread_self(), .bias = 10};
	expected = &first;
	if (wove_pool_dispatch(pool, 2, 0, apply, &first)) return 3;
	// Select one precise allocation or launch boundary for each host case.
	switch (argv[1][0]) {
	case 'w': fault = Window; break;
	case 's': fault = Service; break;
	case 't': fault = Start; break;
	default: return 4;
	}
	if (wove_pool_dispatch(pool, 2, jobs, apply, &first) || fault != None) return 5;
	if (atomic_load(&allocations) != baseline) return 6;
	for (unsigned i = 0; i < jobs; ++i) if (first.rows[i]) return 7;
	// Exercise both single-slot and multi-slot reuse with fresh stack contexts.
	for (unsigned width = 1; width <= 2; ++width) {
		Context context = {.caller = pthread_self(), .bias = width * 10};
		expected = &context;
		if (wove_pool_dispatch(pool, width, jobs, apply, &context) != jobs) return 8;
		for (unsigned i = 0; i < jobs; ++i) if (context.rows[i] != context.bias + i) return 9;
	}
	if (!wove_pool_try_close(pool)) return 10;
	wove_pool_drop(pool);
	return atomic_load(&allocations) ? 11 : 0;
}
