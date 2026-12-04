// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// Native integer types must not depend on generated include nesting.
#include_next <stdint.h>

// The authored native declarations precede this later context at every worker width.
#if defined(WOVE_NATIVE_ORDINARY_MACROS_H)
#ifndef WOVE_ORDINARY_LATE_CONTEXT_WITNESS
#define WOVE_ORDINARY_LATE_CONTEXT_WITNESS
enum { FIXTURE_LATE_CONTEXT_WITNESS = 6 };
#endif

// Keep late replacement distinguishable from the earlier major value without generated line numbers.
#if defined(FIXTURE_LATE_CONTEXT)
#undef FIXTURE_MAJOR
#define FIXTURE_MAJOR FIXTURE_LATE_CONTEXT_WITNESS
#elif defined(FIXTURE_LATE_NAME)
#define fixture_ordinary_score(value) ((value) + (FIXTURE_LATE_CONTEXT_WITNESS << 1) + FIXTURE_EXTRA)
#endif

#endif
