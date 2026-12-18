/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#ifndef WOVE_THREAD_H
#define WOVE_THREAD_H

#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

typedef struct {
	pthread_t id;
	int32_t (*run)(int32_t);
	int32_t value;
} WoveThread;

/* The worker owns the scalar slot until a successful join publishes the result. */
static inline void *wove_thread_entry(void *arg) {
	WoveThread *thread = arg;
	thread->value = thread->run(thread->value);
	return thread;
}

/* Publish a handle only when the new thread has taken responsibility for the slot. */
static inline WoveThread *wove_thread_start(int32_t (*run)(int32_t), int32_t input) {
	WoveThread *thread = malloc(sizeof(*thread));
	if (!thread) return NULL;
	thread->run = run;
	thread->value = input;
	/* On failure no worker can observe the allocation. */
	if (pthread_create(&thread->id, NULL, wove_thread_entry, thread) != 0) {
		free(thread);
		return NULL;
	}
	return thread;
}

/* A cancelled joiner must not abandon the sole join right or free a live frame. */
static inline int32_t wove_thread_join(WoveThread *thread) {
	int previous;
	void *completed;
	if (!thread || pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, &previous)) abort();
	if (pthread_join(thread->id, &completed) || completed != thread) abort();
	int32_t result = thread->value;
	free(thread);
	if (pthread_setcancelstate(previous, NULL)) abort();
	return result;
}

#endif
