// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_NATIVE_ORDINARY_MACROS_H
#define WOVE_NATIVE_ORDINARY_MACROS_H

#define FIXTURE_MAJOR 3U
#define FIXTURE_MINOR 2u
#define FIXTURE_AT_LEAST(major, minor) ((FIXTURE_MAJOR << 16) + FIXTURE_MINOR >= ((major) << 16) + (minor))
#define FIXTURE_HAS_LAYOUT FIXTURE_MAJOR
#define FIXTURE_BONUS (FIXTURE_MAJOR << 1)

#if defined(FIXTURE_CHANGED_REPLACEMENT) && __has_include("unit-0000000.c")
#define FIXTURE_EXTRA 1u
#else
#define FIXTURE_EXTRA 2u
#endif

#if defined(FIXTURE_PASTE)
#include "ordinary-paste.h"
#endif

#if defined(FIXTURE_DYNAMIC)
#define FIXTURE_NUMBERED() __has_include("unit-0000000.c")
#if FIXTURE_NUMBERED()
#define FIXTURE_EXTRA_OFFSET 1
#endif
#endif

#if FIXTURE_AT_LEAST(3, 2) && FIXTURE_HAS_LAYOUT == 3 && FIXTURE_BONUS == 6
enum { FIXTURE_INPUT = 34 };
#else
enum { FIXTURE_INPUT = 0 };
#endif

#ifndef FIXTURE_EXTRA_OFFSET
#define FIXTURE_EXTRA_OFFSET 0
#endif

#if defined(FIXTURE_HIDDEN_PRAGMA)
#include "ordinary-compiler-directive.h"
#endif

// This call has a C declaration and also uses the function-like replacement.
extern int (fixture_ordinary_score)(int value);
#if !defined(FIXTURE_LATE_NAME) && !defined(fixture_ordinary_score)
#define fixture_ordinary_score(value) ((value) + (FIXTURE_MAJOR << 1) + FIXTURE_EXTRA + FIXTURE_EXTRA_OFFSET)
#endif

#endif
