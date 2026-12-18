// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// Observe the library boundary in every generated translation unit.
#include <pthread.h>
#include <stdlib.h>

void *fixture_worker_malloc(size_t size);
void *fixture_worker_calloc(size_t count, size_t size);
void fixture_worker_free(void *pointer);
int fixture_worker_create(pthread_t *thread, const pthread_attr_t *attributes,
    void *(*run)(void *), void *argument);
int fixture_worker_join(pthread_t thread, void **result);

#define malloc fixture_worker_malloc
#define calloc fixture_worker_calloc
#define free fixture_worker_free
#define pthread_create fixture_worker_create
#define pthread_join fixture_worker_join
#ifdef OBSERVE_PIPELINE
_Noreturn void fixture_transfer_abort(void);
#define abort fixture_transfer_abort
#endif
#include "wove_transfer.h"
#ifdef OBSERVE_PIPELINE
#undef abort
#include "wove_thread.h"
#include "wove_pool.h"
#else
#undef pthread_join
#undef pthread_create
#endif
#undef free
#undef calloc
#undef malloc
