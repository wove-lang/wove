// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <math.h>
#include <stdbool.h>

#ifdef __APPLE__
_Static_assert(_Generic(&__sincos, void (*)(double, double *, double *): 1, default: 0), "__sincos ABI");
_Static_assert(_Generic(&__sincosf, void (*)(float, float *, float *): 1, default: 0), "__sincosf ABI");
_Static_assert(_Generic(&__sincospi, void (*)(double, double *, double *): 1, default: 0), "__sincospi ABI");
_Static_assert(_Generic(&__sincospif, void (*)(float, float *, float *): 1, default: 0), "__sincospif ABI");

// Supply zeros, finite fractions, infinities, and a quiet NaN in the native double width.
static inline double paired_wide(int index)
{
	const double values[] = {0.0, -0.0, 0.375, -0.375, 1.0, -1.0, 32.25, INFINITY, -INFINITY, NAN};
	return values[index];
}

// Supply the same test points in the native float width.
static inline float paired_narrow(int index)
{
	return (float)paired_wide(index);
}

// Preserve the sign of zero while allowing the native function's NaN representation.
static inline bool paired_same(double actual, double expected)
{
	return (isnan(actual) && isnan(expected))
		|| (actual == expected && !!signbit(actual) == !!signbit(expected));
}

// Independently call each SDK function and compare both outputs with the Wove calls.
static inline bool paired_match(int index, double sine, double cosine, float sinef, float cosinef,
	double sinepi, double cosinepi, float sinepif, float cosinepif)
{
	double expected_sine, expected_cosine, expected_sinepi, expected_cosinepi;
	float expected_sinef, expected_cosinef, expected_sinepif, expected_cosinepif;
	__sincos(paired_wide(index), &expected_sine, &expected_cosine);
	__sincosf(paired_narrow(index), &expected_sinef, &expected_cosinef);
	__sincospi(paired_wide(index), &expected_sinepi, &expected_cosinepi);
	__sincospif(paired_narrow(index), &expected_sinepif, &expected_cosinepif);
	return paired_same(sine, expected_sine) && paired_same(cosine, expected_cosine)
		&& paired_same(sinef, expected_sinef) && paired_same(cosinef, expected_cosinef)
		&& paired_same(sinepi, expected_sinepi) && paired_same(cosinepi, expected_cosinepi)
		&& paired_same(sinepif, expected_sinepif) && paired_same(cosinepif, expected_cosinepif);
}
#endif
