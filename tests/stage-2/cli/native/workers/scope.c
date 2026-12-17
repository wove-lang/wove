// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include "wove_runtime.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int wove_test_main(int argc, char **argv);
typedef struct { void *pointer; unsigned owner; } Block;
typedef struct {
	void *(*run)(void *);
	void *argument;
	pthread_t thread;
	unsigned identity;
	bool finished;
	bool joined;
} Thread;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static Block blocks[128];
static Thread threads[8];
static unsigned created;
static unsigned joins[8];
static unsigned joined;
static char events[33];
static unsigned event_count;
static unsigned checkpoints;
static unsigned expected_workers;
static unsigned expected_boundary_live;
static const char *expected_events;
static unsigned live;
static unsigned allocated[9];
static unsigned released[9];
static _Thread_local unsigned actor;

// Keep invariant failures visible even when the native profile disables standard assertions.
static void require(bool condition, int line) {
	if (!condition) { fprintf(stderr, "worker scope ledger failed at line %d\n", line); abort(); }
}
#define CHECK(condition) require((condition), __LINE__)

// Retain live allocation identity, including reuse of an already released address.
static void *remember(void *pointer) {
	if (pointer == NULL) { return NULL; }
	CHECK(pthread_mutex_lock(&lock) == 0);
	unsigned empty = 128;
	// Never confuse a reused address with a second simultaneously live allocation.
	for (unsigned index = 0; index < 128; ++index) {
		CHECK(blocks[index].pointer != pointer);
		if (empty == 128 && blocks[index].pointer == NULL) { empty = index; }
	}
	CHECK(empty != 128 && actor <= 8);
	blocks[empty] = (Block){pointer, actor};
	++live;
	++allocated[actor];
	CHECK(pthread_mutex_unlock(&lock) == 0);
	return pointer;
}

// Retain the interleaving of physical creation and retirement at the original call sites.
static void record_event(char kind, unsigned identity) {
	CHECK(actor == 0 && identity > 0 && identity <= 8 && event_count + 2 < sizeof events);
	events[event_count++] = kind;
	events[event_count++] = (char)('0' + identity);
	events[event_count] = '\0';
}

// The original native completion query runs after the lexical scope has returned, before main cleans claimed results.
void fixture_worker_scope_checkpoint(void) {
	CHECK(actor == 0 && ++checkpoints == 1);
	CHECK(created == expected_workers && joined == expected_workers);
	CHECK(strcmp(events, expected_events) == 0);
	CHECK(pthread_mutex_lock(&lock) == 0);
	if (live != expected_boundary_live) { fprintf(stderr, "worker scope boundary has %u live blocks; expected %u\n", live, expected_boundary_live); }
	CHECK(live == expected_boundary_live);
	CHECK(pthread_mutex_unlock(&lock) == 0);
}

// Observe runtime descriptors and receipt frames without changing their allocator.
void *fixture_worker_malloc(size_t size) { return remember(malloc(size)); }

// Observe runtime backing allocations on the actual allocating thread.
void *fixture_worker_calloc(size_t count, size_t size) { return remember(calloc(count, size)); }

// Every runtime block must be released once, on whichever owner performs its cleanup.
void fixture_worker_free(void *pointer) {
	if (pointer == NULL) { return; }
	CHECK(pthread_mutex_lock(&lock) == 0);
	unsigned index = 0;
	// A missing live address is an invalid or repeated cleanup, even after allocator reuse.
	while (index < 128 && blocks[index].pointer != pointer) { ++index; }
	CHECK(index < 128 && live != 0);
	++released[blocks[index].owner];
	blocks[index].pointer = NULL;
	--live;
	CHECK(pthread_mutex_unlock(&lock) == 0);
	free(pointer);
}

// Preserve the runtime's opaque start argument and native return value exactly.
static void *start_thread(void *argument) {
	Thread *thread = argument;
	actor = thread->identity;
	void *result = thread->run(thread->argument);
	CHECK(pthread_mutex_lock(&lock) == 0);
	thread->finished = true;
	CHECK(pthread_mutex_unlock(&lock) == 0);
	return result;
}

// Number actual submissions, rather than depending on any generated function name or frame layout.
int fixture_worker_create(pthread_t *thread, const pthread_attr_t *attributes,
	void *(*run)(void *), void *argument) {
	CHECK(actor == 0 && created < 8);
	Thread *entry = &threads[created++];
	entry->identity = created;
	record_event('C', created);
	entry->run = run;
	entry->argument = argument;
	int result = pthread_create(thread, attributes, start_thread, entry);
	CHECK(result == 0);
	entry->thread = *thread;
	return result;
}

// Observe real retirement order; exclude joined identities because pthread_t values may be reused.
int fixture_worker_join(pthread_t thread, void **result) {
	CHECK(actor == 0 && joined < 8);
	unsigned index = 0;
	// Only one currently unjoined native thread may own this identity.
	while (index < created && (threads[index].joined || !pthread_equal(threads[index].thread, thread))) { ++index; }
	CHECK(index < created);
	joins[joined++] = threads[index].identity;
	record_event('J', threads[index].identity);
	int status = pthread_join(thread, result);
	CHECK(status == 0 && threads[index].finished);
	threads[index].joined = true;
	return status;
}

// Run the unchanged Wove entry with its original empty user argv, then inspect exact native cleanup.
int main(int argc, char **argv) {
	CHECK(argc == 7);
	unsigned expected = (unsigned)atoi(argv[1]);
	unsigned worker_blocks = (unsigned)atoi(argv[3]);
	int expected_status = atoi(argv[4]);
	expected_workers = expected;
	expected_events = argv[5];
	expected_boundary_live = (unsigned)atoi(argv[6]);
	CHECK(expected > 0 && expected <= 8 && strlen(argv[2]) == expected && worker_blocks > 0);
	char *entry_arguments[] = {argv[0], NULL};
	int status = wove_test_main(1, entry_arguments);
	CHECK(status == expected_status && created == expected && joined == expected && checkpoints == 1);
	CHECK(pthread_mutex_lock(&lock) == 0);
	CHECK(live == 0 && allocated[0] > 0 && allocated[0] == released[0]);
	// Each handler's actual result allocations must retire, including results discarded at scope exits.
	for (unsigned index = 0; index < expected; ++index) {
		CHECK(joins[index] == (unsigned)(argv[2][index] - '0'));
		CHECK(threads[index].finished && threads[index].joined);
		CHECK(allocated[index + 1] >= worker_blocks && released[index + 1] == allocated[index + 1]);
	}
	CHECK(pthread_mutex_unlock(&lock) == 0);
	return status;
}
