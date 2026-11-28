// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_NATIVE_FEATURE_PASTE_H
#define WOVE_NATIVE_FEATURE_PASTE_H

// Read FIXTURE_FEATURE_OUTPUT through the same paste shape as __GLIBC_USE.
#define FIXTURE_FEATURE(name) FIXTURE_FEATURE_ ## name

#undef FIXTURE_FEATURE_OUTPUT
#if defined(FIXTURE_CHANGED_PASTE) && __has_include("unit-0000000.c")
#define FIXTURE_FEATURE_OUTPUT 33
#else
#define FIXTURE_FEATURE_OUTPUT 34
#endif

#ifdef FIXTURE_UNKNOWN_PASTE
#include "feature-paste-context.h"
#endif

#ifdef FIXTURE_SHADOW_PASTE
#include "feature-paste-shadow.h"
enum { FIXTURE_INPUT = FIXTURE_FEATURE(OUTPUT) + FIXTURE_SHADOW_RESULT };
#else
enum { FIXTURE_INPUT = FIXTURE_FEATURE(OUTPUT) };
#endif
extern int (fixture_ordinary_score)(int value);
#define fixture_ordinary_score(value) ((value) + 8)

#endif
