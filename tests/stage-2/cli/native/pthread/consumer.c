// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

extern int32_t Query(uint32_t which);
static int (*volatile main_reference)(void) = pthread_main_np;
static int (*volatile threaded_reference)(void) = pthread_is_threaded_np;

struct observations { int main_w, main_c, threaded_w, threaded_c; };
struct context {
	pthread_mutex_t mutex;
	pthread_cond_t condition;
	pthread_t peer;
	bool mutex_ready, condition_ready, created, ready, stop, completed;
	uint32_t joins;
	struct observations before, during, worker, after;
};

// Unexpected native failures must never release backing still visible to a peer.
static void require(bool value)
{
	if (!value) { abort(); }
}

// Compare exact native integers from the actual calling thread, without bool normalization.
static void capture(struct observations *value, bool peer, bool created)
{
	value->main_w = Query(0u);
	value->main_c = main_reference();
	value->threaded_w = Query(1u);
	value->threaded_c = threaded_reference();
	require(value->main_w == value->main_c && value->threaded_w == value->threaded_c);
	require(peer ? value->main_w == 0 : value->main_w != 0);
	if (created) { require(value->threaded_w != 0); }
}

// Publish the peer observation before ready, then remain alive until the main observations finish.
static void *peer_entry(void *raw)
{
	struct context *context = raw;
	require(pthread_mutex_lock(&context->mutex) == 0);
	capture(&context->worker, true, true);
	context->ready = true;
	require(pthread_cond_signal(&context->condition) == 0);
	// The main thread owns the stop transition under the same mutex.
	while (!context->stop) {
		require(pthread_cond_wait(&context->condition, &context->mutex) == 0);
	}
	require(pthread_mutex_unlock(&context->mutex) == 0);
	return NULL;
}

// Join before destroying synchronization objects or releasing the stack context, including partial setup.
static void close_context(struct context *context)
{
	// A created peer is stopped and joined exactly once while its complete backing is still live.
	if (context->created) {
		require(pthread_mutex_lock(&context->mutex) == 0);
		context->stop = true;
		require(pthread_cond_signal(&context->condition) == 0);
		require(pthread_mutex_unlock(&context->mutex) == 0);
		require(pthread_join(context->peer, NULL) == 0);
		context->created = false;
		++context->joins;
	}
	// Only initialized objects are destroyed, in reverse setup order.
	if (context->condition_ready) {
		require(pthread_cond_destroy(&context->condition) == 0);
		context->condition_ready = false;
	}
	// The mutex-only forced failure exercises this final initialized prefix separately.
	if (context->mutex_ready) {
		require(pthread_mutex_destroy(&context->mutex) == 0);
		context->mutex_ready = false;
	}
}

// Cover normal completion, mutex-only failure, live-peer failure, and early completion in distinct contexts.
static void exercise(uint32_t mode)
{
	struct context context = {0};
	capture(&context.before, false, false);
	require(pthread_mutex_init(&context.mutex, NULL) == 0);
	context.mutex_ready = true;
	if (mode == 1u) { goto cleanup; }
	require(pthread_cond_init(&context.condition, NULL) == 0);
	context.condition_ready = true;
	require(pthread_create(&context.peer, NULL, peer_entry, &context) == 0);
	context.created = true;
	require(pthread_mutex_lock(&context.mutex) == 0);
	// Ready publishes the worker result and proves the peer remains blocked through the following main calls.
	while (!context.ready) {
		require(pthread_cond_wait(&context.condition, &context.mutex) == 0);
	}
	require(pthread_mutex_unlock(&context.mutex) == 0);
	if (mode == 2u) { goto cleanup; }
	capture(&context.during, false, true);
	if (mode == 3u) { goto cleanup; }
	context.completed = true;
cleanup:
	close_context(&context);
	capture(&context.after, false, mode != 1u);
	require(!context.created && !context.condition_ready && !context.mutex_ready);
	require(context.joins == (mode == 1u ? 0u : 1u));
	require(context.ready == (mode != 1u));
	require(context.completed == (mode == 0u));
	// Before may already be nonzero under instrumentation; after a joined peer it must remain nonzero.
	if (mode != 1u) {
		require(context.after.threaded_w != 0);
		require(context.worker.main_w == 0);
	}
}

// Keep every lifecycle path in the same independent executable without adding a public callback API.
int main(void)
{
	// Each context owns and joins its own peer before its stack storage can disappear.
	for (uint32_t mode = 0; mode < 4u; ++mode) {
		exercise(mode);
	}
	return 42;
}
