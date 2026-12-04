// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// Keep real host declarations outside interception, including in a mixed native unit.
#include <pthread.h>
#include <stdlib.h>

void *fixture_worker_malloc(size_t size);
void *fixture_worker_calloc(size_t count, size_t size);
void fixture_worker_free(void *pointer);
int fixture_worker_create(pthread_t *thread, const pthread_attr_t *attributes,
    void *(*run)(void *), void *argument);
int fixture_worker_join(pthread_t thread, void **result);

// Intercept exactly the runtime's existing allocation and thread hook boundaries.
#define malloc fixture_worker_malloc
#define calloc fixture_worker_calloc
#define free fixture_worker_free
#define pthread_create fixture_worker_create
#define pthread_join fixture_worker_join
#include WOVE_TRACK_RUNTIME
#undef malloc
#undef calloc
#undef free
#undef pthread_create
#undef pthread_join
