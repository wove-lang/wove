// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stdbool.h>

// Select floating storage only for the final compiler unit's source basename.
typedef __typeof__(__builtin_choose_expr(
    __builtin_strcmp(&__BASE_FILE__[sizeof(__BASE_FILE__) - sizeof("main.c")], "main.c") == 0,
    1.25f, 1UL)) ProbeContext;

// Return and compare the exact type chosen by the frontend's source context.
static inline ProbeContext seed_context(void) { return 1.25f; }
static inline bool matches_context(ProbeContext value) { return value == 1.25f; }
