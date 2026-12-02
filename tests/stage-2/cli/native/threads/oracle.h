// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <threads.h>
#include <stdint.h>
#include <stddef.h>

// Compare all thread and mutex enumeration values in one native ABI call.
static inline _Bool fixture_values(int v0, int v1, int v2, int v3, int v4, int v5, int v6, int v7, int v8) { return v0 == thrd_success && v1 == thrd_busy && v2 == thrd_error && v3 == thrd_nomem && v4 == thrd_timedout && v5 == mtx_plain && v6 == mtx_recursive && v7 == mtx_timed && v8 == TSS_DTOR_ITERATIONS; }
/* Identity-query recipes keep their independent peer alive in an owned native test context. */
#if defined(WOVE_TEST_THREAD_IDENTITY)
#include "identity.h"
#endif
