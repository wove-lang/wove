// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_TEST_OPTIONAL_CALL_MACROS_H
#define WOVE_TEST_OPTIONAL_CALL_MACROS_H

static int fixture_sequence;

static inline int fixture_next(int expected, int value)
{
	return ++fixture_sequence == expected ? value : -100;
}

#define FIXTURE_VALUE 42

#if defined(WRONG_CALL_RESULT)
#define OPTIONAL_CALL(left, right) ((double)((left) + (right)))
#define OPTIONAL_ZERO() 42
#elif defined(ENABLE_CALL_MACROS)
#define OPTIONAL_CALL(left, right) ((left) + (left) + (right))
#define OPTIONAL_ZERO() 42
#elif defined(OBJECT_CALL_MACRO)
#define OPTIONAL_CALL 42
#elif defined(WRONG_CALL_ARITY)
#define OPTIONAL_CALL(value) ((value) * 2)
#elif defined(VARIADIC_CALL_MACRO)
#define OPTIONAL_CALL(left, right, ...) ((left) + (right))
#elif defined(FUNCTION_CALL_NAME)
static inline int OPTIONAL_CALL(int left, int right)
{
	return left + right;
}
#else
#define OPTIONAL_CALL_EXTRA(left, right) ((left) + (right))
#endif

#endif
