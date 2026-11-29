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

#include <float.h>
#include <stdint.h>

_Static_assert(_Generic((HUGE_VALL), long double: 1, default: 0), "HUGE_VALL type");
_Static_assert(_Generic(&frexpl, long double (*)(long double, int *): 1, default: 0), "frexpl ABI");
_Static_assert(_Generic(&modfl, long double (*)(long double, long double *): 1, default: 0), "modfl ABI");
_Static_assert(_Generic(&remquol, long double (*)(long double, long double, int *): 1, default: 0), "remquol ABI");

// Produce native values without selecting a built-in Wove width or examining padding.
static inline long double long_value(int32_t index)
{
	const long double values[] = {0.0L, -0.0L, 0.5L, -0.5L, 1.0L,
		1.0L + LDBL_EPSILON, -1.0L - LDBL_EPSILON, LDBL_MIN, LDBL_TRUE_MIN,
		LDBL_MAX, -LDBL_MAX, HUGE_VALL, -HUGE_VALL, nanl("")};
	return values[index];
}

// Permit native NaN encodings while retaining the sign of every zero.
static inline bool long_same(long double actual, long double expected)
{
	return (isnan(actual) && isnan(expected))
		|| (actual == expected && !!signbit(actual) == !!signbit(expected));
}

// Protect constructor precision independently of values passed back through Wove.
static inline bool long_value_matches(int32_t index, long double actual)
{
	return long_same(actual, long_value(index));
}

// Compare the native error value with the header's exact long-double expression.
static inline bool long_huge_matches(long double actual)
{
	return long_same(actual, HUGE_VALL) && isinf(actual) && !signbit(actual);
}

// Normalize macro truth values exactly as the Wove bool result does.
static inline bool long_unary_matches(long double value, int32_t category, bool finite,
	bool infinite, bool nan_value, bool normal, bool negative)
{
	return category == fpclassify(value) && finite == !!isfinite(value)
		&& infinite == !!isinf(value) && nan_value == !!isnan(value)
		&& normal == !!isnormal(value) && negative == !!signbit(value);
}

// Check every ordered and unordered relation directly on the same native values.
static inline bool long_relations_match(long double left, long double right, bool greater,
	bool greater_equal, bool less, bool less_equal, bool less_greater, bool unordered)
{
	return greater == !!isgreater(left, right) && greater_equal == !!isgreaterequal(left, right)
		&& less == !!isless(left, right) && less_equal == !!islessequal(left, right)
		&& less_greater == !!islessgreater(left, right) && unordered == !!isunordered(left, right);
}

// Compare the returned fraction and only the exponent defined by the native contract.
static inline bool long_frexp_matches(long double value, long double fraction, int32_t exponent)
{
	int expected_exponent = 991;
	long double expected = (frexpl)(value, &expected_exponent);
	return long_same(fraction, expected) && (!isfinite(value) || exponent == expected_exponent);
}

// Check both results of the native integral/fractional decomposition.
static inline bool long_modf_matches(long double value, long double fraction, long double integer)
{
	long double expected_integer = 991.0L;
	long double expected = (modfl)(value, &expected_integer);
	return long_same(fraction, expected) && long_same(integer, expected_integer);
}

// Compare quotient bits only for finite operands with a nonzero divisor.
static inline bool long_remquo_matches(long double left, long double right,
	long double remainder, int32_t quotient)
{
	int expected_quotient = 991;
	long double expected = (remquol)(left, right, &expected_quotient);
	bool defined = isfinite(left) && isfinite(right) && right != 0.0L;
	return long_same(remainder, expected) && (!defined || quotient == expected_quotient);
}

#ifdef iscanonical
// Compare the optional macro using native operands from the same selected header.
static inline bool long_optional_iscanonical(long double value, bool actual)
{
	return actual == !!iscanonical(value);
}
#endif

#ifdef issignaling
// Compare the optional macro using native operands from the same selected header.
static inline bool long_optional_issignaling(long double value, bool actual)
{
	return actual == !!issignaling(value);
}
#endif

#ifdef issubnormal
// Compare the optional macro using native operands from the same selected header.
static inline bool long_optional_issubnormal(long double value, bool actual)
{
	return actual == !!issubnormal(value);
}
#endif

#ifdef iszero
// Compare the optional macro using native operands from the same selected header.
static inline bool long_optional_iszero(long double value, bool actual)
{
	return actual == !!iszero(value);
}
#endif

#ifdef iseqsig
// Compare the optional macro using native operands from the same selected header.
static inline bool long_optional_iseqsig(long double left, long double right, bool actual)
{
	return actual == !!iseqsig(left, right);
}
#endif

#ifdef WOVE_TEST_LONG_CANONICAL
_Static_assert(_Generic(&canonicalizel, int (*)(long double *, const long double *): 1, default: 0), "canonicalizel ABI");
// Verify the canonicalization status and the value in caller-owned storage.
static inline bool long_canonical_matches(const long double *value, const long double *actual, int32_t status)
{
	long double expected = 0.5L;
	int expected_status = (canonicalizel)(&expected, value);
	return status == expected_status && (status != 0 || long_same(*actual, expected));
}
#endif

#ifdef WOVE_TEST_LONG_SINCOS
_Static_assert(_Generic(&sincosl, void (*)(long double, long double *, long double *): 1, default: 0), "sincosl ABI");
// Compare both writable results without narrowing the native input or results.
static inline bool long_sincos_matches(long double value, long double sine, long double cosine)
{
	long double expected_sine = 991.0L, expected_cosine = 991.0L;
	(sincosl)(value, &expected_sine, &expected_cosine);
	return long_same(sine, expected_sine) && long_same(cosine, expected_cosine);
}
#endif

#ifdef WOVE_TEST_LONG_LGAMMA
_Static_assert(_Generic(&lgammal_r, long double (*)(long double, int *): 1, default: 0), "lgammal_r ABI");
// Sign output is compared only away from poles and non-finite inputs.
static inline bool long_lgamma_matches(long double value, long double result, int32_t sign)
{
	int expected_sign = 991;
	long double expected = (lgammal_r)(value, &expected_sign);
	bool pole = isfinite(value) && value <= 0.0L && floorl(value) == value;
	return long_same(result, expected) && (!isfinite(value) || pole || sign == expected_sign);
}
#endif
