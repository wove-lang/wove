// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_PARALLEL_NATIVE_OVERLOADABLE_H
#define WOVE_PARALLEL_NATIVE_OVERLOADABLE_H

#define FIXTURE_OVERLOADABLE __attribute__((__overloadable__))

extern int fixture_overload(int value) FIXTURE_OVERLOADABLE;
extern int fixture_overload(unsigned int value) FIXTURE_OVERLOADABLE;
extern int fixture_apply(int (*callback)(unsigned int), unsigned int value);

#ifdef FIXTURE_SIZED_OVERLOAD
extern int fixture_overload(const char *const input __attribute__((__pass_object_size__(0)))) FIXTURE_OVERLOADABLE;
#endif

#ifndef FIXTURE_OUT_OF_LINE
extern inline __attribute__((__gnu_inline__)) int fixture_forward(int value) {
#if defined(FIXTURE_CHANGED_OVERLOAD) && __has_include("unit-0000000.c")
	return fixture_overload(20U);
#else
	return fixture_overload(value);
#endif
}

extern inline __attribute__((__gnu_inline__)) int fixture_forward_address(unsigned int value) {
	return fixture_apply(&fixture_overload, value);
}
#endif

#endif
