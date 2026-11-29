// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_TEST_MATH_ORDER_H
#define WOVE_TEST_MATH_ORDER_H

#include <math.h>
#include <stdbool.h>

_Static_assert(_Generic(&(totalorder), int (*)(const double *, const double *): 1, default: 0), "totalorder prototype");
_Static_assert(_Generic(&(totalorderf), int (*)(const float *, const float *): 1, default: 0), "totalorderf prototype");
_Static_assert(_Generic(&(totalorderl), int (*)(const long double *, const long double *): 1, default: 0), "totalorderl prototype");
_Static_assert(_Generic(&(totalordermag), int (*)(const double *, const double *): 1, default: 0), "totalordermag prototype");
_Static_assert(_Generic(&(totalordermagf), int (*)(const float *, const float *): 1, default: 0), "totalordermagf prototype");
_Static_assert(_Generic(&(totalordermagl), int (*)(const long double *, const long double *): 1, default: 0), "totalordermagl prototype");

// Supply signed zero, finite values, infinities, and a quiet NaN at the native width.
static inline float sample_f32(int index)
{
	const float values[] = { -0.0, 0.0, -2.0, 1.0, -INFINITY, INFINITY, NAN };
	return values[index];
}

// Supply signed zero, finite values, infinities, and a quiet NaN at the native width.
static inline double sample_f64(int index)
{
	const double values[] = { -0.0, 0.0, -2.0, 1.0, -INFINITY, INFINITY, NAN };
	return values[index];
}

// Supply signed zero, finite values, infinities, and a quiet NaN at the native width.
static inline long double sample_long(int index)
{
	const long double values[] = { -0.0, 0.0, -2.0, 1.0, -INFINITY, INFINITY, NAN };
	return values[index];
}

// Compute the same ordering relations directly in C from independent native values.
static inline bool orders_match(int left, int right,
	int order, int orderf, int orderl, int magnitude, int magnitudef, int magnitudel)
{
	const double left_wide = sample_f64(left);
	const double right_wide = sample_f64(right);
	const float left_narrow = sample_f32(left);
	const float right_narrow = sample_f32(right);
	const long double left_long = sample_long(left);
	const long double right_long = sample_long(right);
	return !!order == !!(totalorder)(&left_wide, &right_wide)
		&& !!orderf == !!(totalorderf)(&left_narrow, &right_narrow)
		&& !!orderl == !!(totalorderl)(&left_long, &right_long)
		&& !!magnitude == !!(totalordermag)(&left_wide, &right_wide)
		&& !!magnitudef == !!(totalordermagf)(&left_narrow, &right_narrow)
		&& !!magnitudel == !!(totalordermagl)(&left_long, &right_long);
}

#endif
