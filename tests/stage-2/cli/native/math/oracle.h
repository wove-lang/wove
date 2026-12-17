// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include "user.h"
#include <stdbool.h>
#include <stdint.h>

#ifdef __APPLE__
// Compare both output positions at a fraction where the pi variants differ.
static inline bool paired_match(double sine, double cosine, float sinef, float cosinef,
	double sinepi, double cosinepi, float sinepif, float cosinepif)
{
	double s, c, sp, cp;
	float sf, cf, spf, cpf;
	__sincos(0.375, &s, &c);
	__sincosf(0.375f, &sf, &cf);
	__sincospi(0.375, &sp, &cp);
	__sincospif(0.375f, &spf, &cpf);
	return sine == s && cosine == c && sinef == sf && cosinef == cf
		&& sinepi == sp && cosinepi == cp && sinepif == spf && cosinepif == cpf;
}
#endif

#ifdef WOVE_TEST_LONG
#include <float.h>

// Keep bits below double precision and choose a negative gamma sign.
static inline long double sample(void) { return -0.5L - LDBL_EPSILON; }

// Check the independent writable outputs and the native scalar return.
static inline int32_t long_results(long double sine, long double cosine, long double gamma,
	int32_t sign, int32_t status, long double canonical)
{
	long double input = sample(), s, c, expected;
	int expected_sign;
	sincosl(input, &s, &c);
	if (sine != s || cosine != c) return 1;
	long double result = lgammal_r(input, &expected_sign);
	if (gamma != result || sign != expected_sign) return 2;
	int expected_status = canonicalizel(&expected, &input);
	if (status != expected_status || (status == 0 && canonical != expected)) return 3;
	return 0;
}
#endif

// Long-double output checks do not require the separate IEC neighbor types.
#if defined(__linux__) && !defined(WOVE_TEST_LONG)
// Supply exact native inputs even when feature flags hide the neighbor functions.
static inline _Float32 next_selection32(void) { return (_Float32)1; }
// Supply a native double-width input.
static inline _Float64 next_selection64(void) { return (_Float64)1; }
// Keep the extended type separate from Float64.
static inline _Float32x next_selection32x(void) { return (_Float32x)1; }
// Preserve the native extended precision.
static inline _Float64x next_selection64x(void) { return (_Float64x)1; }
// Supply an exact quad-precision input.
static inline _Float128 next_selection128(void) { return (_Float128)1; }

#ifdef WOVE_TEST_NEIGHBORS
// A one-step difference from one exposes direction swaps and precision loss.
static inline bool match32(_Float32 up, _Float32 down)
{
	return up == nextupf32(1) && down == nextdownf32(1);
}
// Verify both results at native Float64 precision.
static inline bool match64(_Float64 up, _Float64 down)
{
	return up == nextupf64(1) && down == nextdownf64(1);
}
// Verify both results for the distinct Float32x binding.
static inline bool match32x(_Float32x up, _Float32x down)
{
	return up == nextupf32x(1) && down == nextdownf32x(1);
}
// Compare Float64x values without inspecting storage padding.
static inline bool match64x(_Float64x up, _Float64x down)
{
	return up == nextupf64x(1) && down == nextdownf64x(1);
}
// Compare Float128 without a narrower intermediate.
static inline bool match128(_Float128 up, _Float128 down)
{
	return up == nextupf128(1) && down == nextdownf128(1);
}
#endif
#endif
