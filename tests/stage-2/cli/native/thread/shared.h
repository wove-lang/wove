/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#ifndef SHARED_CONTEXT_H
#define SHARED_CONTEXT_H
#include <stdint.h>
#include <pthread.h>
#include <stdlib.h>

typedef struct {
	int32_t (*read)(const void *, int32_t);
	const int32_t *bias;
	int32_t output;
} SharedCall;

/* Read the original borrowed scalar while the bridge owns the call frame. */
static void *read_shared(void *frame) {
	SharedCall *call = frame;
	call->output = call->read(call->bias, 2);
	return NULL;
}

/* Return only after the callback releases the caller's context. */
static inline int32_t apply_shared(int32_t (*read)(const void *, int32_t), const int32_t *bias) {
	SharedCall call = {read, bias, 0};
	pthread_t thread;
	if (pthread_create(&thread, NULL, read_shared, &call)) abort();
	if (pthread_join(thread, NULL)) abort();
	return call.output;
}
#endif
