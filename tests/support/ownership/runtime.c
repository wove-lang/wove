/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

/* Intercept only the original runtime member inside an unchanged aggregation unit. */
#include <stdlib.h>
void *tracked_malloc(size_t size);
void *tracked_calloc(size_t count, size_t size);
void tracked_free(void *pointer);

#define malloc tracked_malloc
#define calloc tracked_calloc
#define free tracked_free
#include WOVE_TRACK_RUNTIME
#undef malloc
#undef calloc
#undef free
