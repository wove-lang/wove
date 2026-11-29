// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_PARALLEL_NATIVE_OBJECT_SIZE_MACROS_H
#define WOVE_PARALLEL_NATIVE_OBJECT_SIZE_MACROS_H

#define FIXTURE_FORTIFY_LEVEL 2
#define FIXTURE_BOS(pointer) __builtin_object_size (pointer, FIXTURE_FORTIFY_LEVEL > 1)
#define FIXTURE_BOS0(pointer) __builtin_object_size (pointer, 0)

#if defined(FIXTURE_DYNAMIC_SIZE)
#define FIXTURE_OBJECT_SIZE(pointer) __builtin_dynamic_object_size (pointer, 1)
#define FIXTURE_OBJECT_SIZE0(pointer) __builtin_dynamic_object_size (pointer, 0)
#else
#define FIXTURE_OBJECT_SIZE(pointer) FIXTURE_BOS (pointer)
#define FIXTURE_OBJECT_SIZE0(pointer) FIXTURE_BOS0 (pointer)
#endif

#if defined(FIXTURE_UNUSED_OBJECT_SIZE)
enum { FIXTURE_INPUT = 42 };
#elif defined(FIXTURE_UNPROVED_OBJECT_SIZE)
enum { FIXTURE_INPUT = 38 + FIXTURE_OBJECT_SIZE("abc") };
#else
enum {
	FIXTURE_INPUT = FIXTURE_OBJECT_SIZE("01234567890123456789012345678901234567890"),
	FIXTURE_SMALL_SIZE = FIXTURE_OBJECT_SIZE("abc")
};
#endif

extern int fixture_object_size(void);

#if defined(__APPLE__)
extern int fixture_ordinary_score(int value) __asm__("_abs");
#else
extern int fixture_ordinary_score(int value) __asm__("abs");
#endif

#endif
