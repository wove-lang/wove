/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#ifndef WOVE_TRANSFER_H
#define WOVE_TRANSFER_H

#include <pthread.h>
#include <stdlib.h>
#include "wove_runtime.h"

typedef struct {
	pthread_t id;
	wvrt_exchange value;
} WoveTransfer;

/* A dedicated invocation uses only the operation supplied by the owning adapter. */
static inline void *wove_transfer_entry(void *arg) {
	wvrt_exchange *value = arg;
	if (pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, NULL)) abort();
	if (!value->adapter(value, NULL, WVRT_EXCHANGE_INVOKE)) abort();
	return value;
}

/* Once admitted, the native thread owns the job independently of the caller's replacement. */
static inline WoveTransfer *wove_transfer_start(wvrt_exchange_adapter run, void *peer) {
	WoveTransfer *thread = calloc(1, sizeof *thread);
	if (!thread) return NULL;
	wvrt_exchange *value = &thread->value;
	/* Prepare all replacement storage before exchanging a single owner. */
	if (!run(value, peer, WVRT_EXCHANGE_PREPARE)) {
		free(thread);
		return NULL;
	}
	if (!run(value, peer, WVRT_EXCHANGE_SWAP)) abort();
	/* A launch refusal has no competing reader, so reverse the exchange before cleanup. */
	if (pthread_create(&thread->id, NULL, wove_transfer_entry, value)) {
		if (!run(value, peer, WVRT_EXCHANGE_SWAP)) abort();
		if (!run(value, NULL, WVRT_EXCHANGE_DROP)) abort();
		free(thread);
		return NULL;
	}
	return thread;
}

/* Wait for exclusive ownership before collecting or discarding a result. */
static inline bool wove_transfer_join(WoveTransfer *thread, wvrt_exchange_adapter receive, void *peer) {
	int previous;
	void *completed;
	if (pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, &previous)) abort();
	wvrt_exchange *value = &thread->value;
	if (pthread_join(thread->id, &completed) || completed != value) abort();
	bool collected = receive && receive(value, peer, WVRT_EXCHANGE_SWAP);
	if (!value->adapter(value, NULL, WVRT_EXCHANGE_DROP)) abort();
	free(thread);
	if (pthread_setcancelstate(previous, NULL)) abort();
	return collected;
}

/* Lexical cleanup consumes the same join right without exposing the completed payload. */
static inline void wove_transfer_drop(WoveTransfer *thread) {
	(void)wove_transfer_join(thread, NULL, NULL);
}

#endif
