// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include "dispatch-cancel.h"
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>

static pthread_t producer;
static atomic_uint completed;

// Request cancellation while a service has the first exclusive item and shared context.
void cancel_producer(uint32_t cookie, uint32_t index) {
	if (cookie != 1747 || pthread_equal(producer, pthread_self())) abort();
	if (index != atomic_load(&completed)) abort();
	if (index == 0 && pthread_cancel(producer) != 0) abort();
	atomic_fetch_add(&completed, 1);
}

// Only a real cancellation after the final callback may complete this case.
static void drained(void *unused) {
	(void)unused;
	_Exit(atomic_load(&completed) == 9 ? 0 : 2);
}

// The callback runs synchronously on the submitting thread with deferred cancellation.
int32_t observe_cancel(void (*run)(void)) {
	producer = pthread_self();
	pthread_cleanup_push(drained, NULL);
	run();
	pthread_testcancel();
	pthread_cleanup_pop(0);
	return 1;
}
