// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_LARGE_CONTEXT_H
#define WOVE_LARGE_CONTEXT_H

#include <stdint.h>

#define WOVE_CONTEXT_0(value) value
#define WOVE_CONTEXT_1(value) WOVE_CONTEXT_0(value) WOVE_CONTEXT_0(value)
#define WOVE_CONTEXT_2(value) WOVE_CONTEXT_1(value) WOVE_CONTEXT_1(value)
#define WOVE_CONTEXT_3(value) WOVE_CONTEXT_2(value) WOVE_CONTEXT_2(value)
#define WOVE_CONTEXT_4(value) WOVE_CONTEXT_3(value) WOVE_CONTEXT_3(value)
#define WOVE_CONTEXT_5(value) WOVE_CONTEXT_4(value) WOVE_CONTEXT_4(value)
#define WOVE_CONTEXT_6(value) WOVE_CONTEXT_5(value) WOVE_CONTEXT_5(value)
#define WOVE_CONTEXT_7(value) WOVE_CONTEXT_6(value) WOVE_CONTEXT_6(value)
#define WOVE_CONTEXT_8(value) WOVE_CONTEXT_7(value) WOVE_CONTEXT_7(value)
#define WOVE_CONTEXT_9(value) WOVE_CONTEXT_8(value) WOVE_CONTEXT_8(value)
#define WOVE_CONTEXT_10(value) WOVE_CONTEXT_9(value) WOVE_CONTEXT_9(value)
#define WOVE_CONTEXT_11(value) WOVE_CONTEXT_10(value) WOVE_CONTEXT_10(value)
#define WOVE_CONTEXT_12(value) WOVE_CONTEXT_11(value) WOVE_CONTEXT_11(value)

// Keep a real declaration body whose JSON AST exceeds the former 16 MiB bound.
static inline int32_t fixture_large_context(int32_t value)
{
	WOVE_CONTEXT_12(value += 0;)
	return value;
}

#ifdef WOVE_LEGACY
static inline uint32_t fixture_increment(int32_t value)
{
	return (uint32_t)value + 1u;
}
#else
static inline int32_t fixture_increment(int32_t value)
{
	return value + 1;
}
#endif

#endif
