// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// Keep real host declarations outside interception, including in a mixed native unit.
#include <pthread.h>
#include <stdlib.h>

void *fixture_worker_malloc(size_t size);
void *fixture_worker_calloc(size_t count, size_t size);
void fixture_worker_free(void *pointer);
// Intercept exactly the runtime's existing allocation boundaries.
#define malloc fixture_worker_malloc
#define calloc fixture_worker_calloc
#define free fixture_worker_free
#include WOVE_TRACK_RUNTIME
#undef malloc
#undef calloc
#undef free
