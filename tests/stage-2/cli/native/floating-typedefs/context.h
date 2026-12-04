// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stdbool.h>

// Keep filename comparisons inside the actual source string even for a short relative path.
#define FIXTURE_SOURCE_TAIL(suffix) (&__BASE_FILE__[sizeof(__BASE_FILE__) >= sizeof(suffix) ? \
    sizeof(__BASE_FILE__) - sizeof(suffix) : 0])

// Select floating storage for legacy main.c and the fixture's numbered native units; probe.c stays negative.
typedef __typeof__(__builtin_choose_expr(
    __builtin_strcmp(FIXTURE_SOURCE_TAIL("main.c"), "main.c") == 0 ||
    ((__builtin_strncmp(FIXTURE_SOURCE_TAIL("unit-0.c"), "unit-", 5) == 0 ||
      __builtin_strncmp(FIXTURE_SOURCE_TAIL("unit-00.c"), "unit-", 5) == 0) &&
     __builtin_strcmp(FIXTURE_SOURCE_TAIL(".c"), ".c") == 0),
    1.25f, 1UL)) ProbeContext;

// Return and compare the exact type chosen by the frontend's source context.
static inline ProbeContext seed_context(void) { return 1.25f; }
static inline bool matches_context(ProbeContext value) { return value == 1.25f; }
