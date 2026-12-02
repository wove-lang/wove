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

#if defined(__linux__) && (defined(WOVE_TEST_NATIVE_NEXT) || defined(WOVE_TEST_NATIVE_NEXT_F32X) || defined(WOVE_TEST_NATIVE_NEXT_F64X) || defined(WOVE_TEST_NATIVE_NEXT_F128))
#include <errno.h>
#include <fenv.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const uint32_t next_bits32[] = {
	0x00000000, 0x80000000, 0x00000001, 0x80000001, 0x00000002, 0x80000002,
	0x007ffffe, 0x807ffffe, 0x007fffff, 0x807fffff, 0x00800000, 0x80800000,
	0x00800001, 0x80800001, 0x3f7fffff, 0xbf7fffff, 0x3f800000, 0xbf800000,
	0x3f800001, 0xbf800001, 0x7f7ffffe, 0xff7ffffe, 0x7f7fffff, 0xff7fffff,
	0x7f800000, 0xff800000, 0x7fc12345, 0xffc23456, 0x7f812345, 0xff823456
};
static const uint64_t next_bits64[] = {
	UINT64_C(0x0000000000000000), UINT64_C(0x8000000000000000),
	UINT64_C(0x0000000000000001), UINT64_C(0x8000000000000001),
	UINT64_C(0x0000000000000002), UINT64_C(0x8000000000000002),
	UINT64_C(0x000ffffffffffffe), UINT64_C(0x800ffffffffffffe),
	UINT64_C(0x000fffffffffffff), UINT64_C(0x800fffffffffffff),
	UINT64_C(0x0010000000000000), UINT64_C(0x8010000000000000),
	UINT64_C(0x0010000000000001), UINT64_C(0x8010000000000001),
	UINT64_C(0x3fefffffffffffff), UINT64_C(0xbfefffffffffffff),
	UINT64_C(0x3ff0000000000000), UINT64_C(0xbff0000000000000),
	UINT64_C(0x3ff0000000000001), UINT64_C(0xbff0000000000001),
	UINT64_C(0x7feffffffffffffe), UINT64_C(0xffeffffffffffffe),
	UINT64_C(0x7fefffffffffffff), UINT64_C(0xffefffffffffffff),
	UINT64_C(0x7ff0000000000000), UINT64_C(0xfff0000000000000),
	UINT64_C(0x7ff8123456789abc), UINT64_C(0xfff823456789abcd),
	UINT64_C(0x7ff0123456789abc), UINT64_C(0xfff023456789abcd)
};
enum { next_case_count = sizeof next_bits32 / sizeof next_bits32[0] };
static const int next_modes[] = { FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO };

// Volatile native call targets keep the reference calls independent under optimized compilation.
static _Float32 (*volatile next_ref_up32)(_Float32) = nextupf32;
static _Float32 (*volatile next_ref_down32)(_Float32) = nextdownf32;
#if defined(WOVE_TEST_NATIVE_NEXT_F128)
#include "float128.h"
// Use actual native Float128 values and its own independent neighbor operations.
typedef _Float128 fixture_next_wide;
static fixture_next_wide (*volatile next_ref_up64)(fixture_next_wide) = nextupf128;
static fixture_next_wide (*volatile next_ref_down64)(fixture_next_wide) = nextdownf128;
enum { next_first_operation = 2 };
#define FIXTURE_NEXT_WIDE_NAME "Float128"
#define FIXTURE_NEXT_WIDE_SAME fixture_f128_same
#define FIXTURE_NEXT_WIDE_STORAGE fixture_f128_storage
#define FIXTURE_NEXT_WIDE_SEED fixture_f128_seed
#define FIXTURE_NEXT_WIDE_CONTROL fixture_f128_comparison_control
#define FIXTURE_NEXT_WIDE_DUMP fixture_f128_dump
#elif defined(WOVE_TEST_NATIVE_NEXT_F64X)
#include "float64x.h"
// Native Float64x objects use their recorded target semantic representation.
typedef _Float64x fixture_next_wide;
static fixture_next_wide (*volatile next_ref_up64)(fixture_next_wide) = nextupf64x;
static fixture_next_wide (*volatile next_ref_down64)(fixture_next_wide) = nextdownf64x;
enum { next_first_operation = 2 };
#define FIXTURE_NEXT_WIDE_NAME "Float64x"
#define FIXTURE_NEXT_WIDE_SAME fixture_f64x_same
#define FIXTURE_NEXT_WIDE_STORAGE fixture_f64x_storage
#define FIXTURE_NEXT_WIDE_SEED fixture_f64x_seed
#define FIXTURE_NEXT_WIDE_CONTROL fixture_f64x_comparison_control
#define FIXTURE_NEXT_WIDE_DUMP fixture_f64x_dump
#elif defined(WOVE_TEST_NATIVE_NEXT_F32X)
// Instantiate the wide recipe with actual Float32x objects and its own native operations.
typedef _Float32x fixture_next_wide;
static fixture_next_wide (*volatile next_ref_up64)(fixture_next_wide) = nextupf32x;
static fixture_next_wide (*volatile next_ref_down64)(fixture_next_wide) = nextdownf32x;
enum { next_first_operation = 2 };
#define FIXTURE_NEXT_WIDE_NAME "Float32x"
#else
typedef _Float64 fixture_next_wide;
static fixture_next_wide (*volatile next_ref_up64)(fixture_next_wide) = nextupf64;
static fixture_next_wide (*volatile next_ref_down64)(fixture_next_wide) = nextdownf64;
enum { next_first_operation = 0 };
#define FIXTURE_NEXT_WIDE_NAME "Float64"
#endif

// Compare only semantic native bits and classification for the selected wide recipe.
static inline bool next_same_wide(const void *actual, const void *expected) {
#if defined(WOVE_TEST_NATIVE_NEXT_F64X) || defined(WOVE_TEST_NATIVE_NEXT_F128)
	return FIXTURE_NEXT_WIDE_SAME(actual, expected);
#else
	return memcmp(actual, expected, sizeof(fixture_next_wide)) == 0;
#endif
}

typedef struct fixture_next_context {
	fenv_t original;
	fenv_t quiet;
	int original_errno;
	int original_round;
	int original_flags;
	int original_enabled;
	int mode;
	int seeded;
	_Float32 values32[next_case_count];
	fixture_next_wide values64[next_case_count];
	bool seen[4][4][2][next_case_count];
} fixture_next_context;

static int next_live;
static int next_drops;
static int next_restores;
static int next_bad_restore;

// Restore the captured native state and errno, then release exactly this private environment owner.
static inline void next_drop(fixture_next_context *context) {
	if (!context) return;
	int original_errno = context->original_errno;
	if (fesetenv(&context->original) != 0 || fegetround() != context->original_round
		|| fetestexcept(FE_ALL_EXCEPT) != context->original_flags
		|| fegetexcept() != context->original_enabled) ++next_bad_restore;
	++next_restores;
	++next_drops;
	--next_live;
	free(context);
	errno = original_errno;
}

// Save the caller's environment before allocation and seed native objects without evaluating their NaNs.
static inline fixture_next_context *next_new(int fail_after_hold) {
	int original_errno = errno;
	fenv_t original;
	if (fegetenv(&original) != 0) return NULL;
	int original_round = fegetround();
	int original_flags = fetestexcept(FE_ALL_EXCEPT);
	int original_enabled = fegetexcept();
#if defined(WOVE_TEST_NATIVE_NEXT_F64X) || defined(WOVE_TEST_NATIVE_NEXT_F128)
	if (!FIXTURE_NEXT_WIDE_STORAGE()) return NULL;
#else
	if (sizeof(_Float32) != sizeof(uint32_t) || sizeof(fixture_next_wide) != sizeof(uint64_t)) return NULL;
#endif
	fixture_next_context *context = calloc(1, sizeof *context);
	if (!context) return NULL;
	++next_live;
	context->original = original;
	context->original_errno = original_errno;
	context->original_round = original_round;
	context->original_flags = original_flags;
	context->original_enabled = original_enabled;
	fenv_t discarded;
	if (feholdexcept(&discarded) != 0 || fegetenv(&context->quiet) != 0) {
		next_drop(context);
		return NULL;
	}
	if (fail_after_hold) { next_drop(context); return NULL; }
	for (int index = 0; index < next_case_count; ++index) {
		memcpy(&context->values32[index], &next_bits32[index], sizeof(_Float32));
#if defined(WOVE_TEST_NATIVE_NEXT_F64X) || defined(WOVE_TEST_NATIVE_NEXT_F128)
		if (!FIXTURE_NEXT_WIDE_SEED(&context->values64[index], index)) { next_drop(context); return NULL; }
#else
		memcpy(&context->values64[index], &next_bits64[index], sizeof(fixture_next_wide));
#endif
	}
#if defined(WOVE_TEST_NATIVE_NEXT_F64X) || defined(WOVE_TEST_NATIVE_NEXT_F128)
	if (!FIXTURE_NEXT_WIDE_CONTROL()) { next_drop(context); return NULL; }
#endif
	return context;
}

// Supply the number of paired zero, subnormal, boundary, infinity and quiet/signaling-NaN inputs.
static inline int next_count(void) { return next_case_count; }

// Produce an exact native narrow value without replacing its Wove alias with a builtin floating type.
static inline _Float32 next_input32(fixture_next_context *context, int index) { return context->values32[index]; }

// Produce the corresponding native wide value without changing its raw representation.
static inline fixture_next_wide next_input64(fixture_next_context *context, int index) { return context->values64[index]; }

#if defined(WOVE_TEST_NATIVE_NEXT_F64X) || defined(WOVE_TEST_NATIVE_NEXT_F128)
// Match the typed native producer's actual ABI transport before resetting state for the reference operation.
static fixture_next_wide (*volatile next_ref_input64)(fixture_next_context *, int) = next_input64;
#endif

// Reset only the private non-stop state and establish the same requested rounding/sticky flags for each call.
static inline bool next_prepare(fixture_next_context *context, int mode, int seeded) {
	if (mode < 0 || mode >= 4 || seeded < 0 || seeded >= 2) return false;
	if (fesetenv(&context->quiet) != 0 || fesetround(next_modes[mode]) != 0) return false;
	if (seeded && feraiseexcept(FE_DIVBYZERO | FE_INEXACT) != 0) return false;
	context->mode = mode;
	context->seeded = seeded;
	errno = ERANGE;
	return true;
}

// Read exception status before any reference result or bit comparisons are evaluated.
static inline int next_flags(void) { return fetestexcept(FE_ALL_EXCEPT); }

// Observe the actual post-call rounding mode independently of the test's requested value.
static inline int next_round(void) { return fegetround(); }

// Compare exact native input/result bytes and replay the actual narrow operation with an independent call.
static inline bool next_observe32(fixture_next_context *context, int index, bool down,
		_Float32 input, _Float32 actual, int actual_errno, int actual_flags, int actual_round) {
	int mode = context->mode, seeded = context->seeded, operation = down ? 1 : 0;
	if (index < 0 || index >= next_case_count || context->seen[operation][mode][seeded][index]
		|| memcmp(&input, &context->values32[index], sizeof input) != 0) return false;
	unsigned char actual_bits[sizeof actual];
	memcpy(actual_bits, &actual, sizeof actual);
	if (!next_prepare(context, mode, seeded)) return false;
	_Float32 expected = down ? next_ref_down32(context->values32[index]) : next_ref_up32(context->values32[index]);
	int expected_errno = errno;
	int expected_flags = fetestexcept(FE_ALL_EXCEPT);
	int expected_round = fegetround();
	bool valid = memcmp(actual_bits, &expected, sizeof expected) == 0
		&& actual_errno == expected_errno && actual_flags == expected_flags && actual_round == expected_round;
	if (!valid) {
		uint32_t actual_word, expected_word;
		memcpy(&actual_word, actual_bits, sizeof actual_word);
		memcpy(&expected_word, &expected, sizeof expected_word);
		fprintf(stderr, "Float32 case=%d down=%d mode=%d seeded=%d bits=%08lx/%08lx errno=%d/%d flags=%d/%d round=%d/%d\n",
			index, down, mode, seeded, (unsigned long)actual_word, (unsigned long)expected_word,
			actual_errno, expected_errno, actual_flags, expected_flags, actual_round, expected_round);
	}
	if (valid) context->seen[operation][mode][seeded][index] = true;
	return valid;
}

// Compare the wide operation's own native bits and fenv behavior rather than assuming nextafter semantics.
static inline bool next_observe64(fixture_next_context *context, int index, bool down,
		fixture_next_wide input, fixture_next_wide actual, int actual_errno, int actual_flags, int actual_round) {
	int mode = context->mode, seeded = context->seeded, operation = down ? 3 : 2;
#if defined(WOVE_TEST_NATIVE_NEXT_F64X) || defined(WOVE_TEST_NATIVE_NEXT_F128)
	if (index < 0 || index >= next_case_count || context->seen[operation][mode][seeded][index]) return false;
	fixture_next_wide reference_input = next_ref_input64(context, index);
	if (!next_same_wide(&input, &reference_input)) {
		fprintf(stderr, FIXTURE_NEXT_WIDE_NAME " input case=%d actual=", index); FIXTURE_NEXT_WIDE_DUMP(&input);
		fprintf(stderr, " native-producer="); FIXTURE_NEXT_WIDE_DUMP(&reference_input); fprintf(stderr, "\n");
		return false;
	}
#else
	if (index < 0 || index >= next_case_count || context->seen[operation][mode][seeded][index]
		|| !next_same_wide(&input, &context->values64[index])) return false;
#endif
	unsigned char actual_bits[sizeof actual];
	memcpy(actual_bits, &actual, sizeof actual);
	if (!next_prepare(context, mode, seeded)) return false;
#if defined(WOVE_TEST_NATIVE_NEXT_F64X) || defined(WOVE_TEST_NATIVE_NEXT_F128)
	fixture_next_wide expected = down ? next_ref_down64(reference_input) : next_ref_up64(reference_input);
#else
	fixture_next_wide expected = down ? next_ref_down64(context->values64[index]) : next_ref_up64(context->values64[index]);
#endif
	int expected_errno = errno;
	int expected_flags = fetestexcept(FE_ALL_EXCEPT);
	int expected_round = fegetround();
	bool valid = next_same_wide(actual_bits, &expected)
		&& actual_errno == expected_errno && actual_flags == expected_flags && actual_round == expected_round;
	if (!valid) {
#if defined(WOVE_TEST_NATIVE_NEXT_F64X) || defined(WOVE_TEST_NATIVE_NEXT_F128)
		fprintf(stderr, FIXTURE_NEXT_WIDE_NAME " case=%d down=%d mode=%d seeded=%d actual=", index, down, mode, seeded);
		FIXTURE_NEXT_WIDE_DUMP(actual_bits); fprintf(stderr, " expected="); FIXTURE_NEXT_WIDE_DUMP(&expected);
		fprintf(stderr, " errno=%d/%d flags=%d/%d round=%d/%d\n", actual_errno, expected_errno,
			actual_flags, expected_flags, actual_round, expected_round);
#else
		uint64_t actual_word, expected_word;
		memcpy(&actual_word, actual_bits, sizeof actual_word);
		memcpy(&expected_word, &expected, sizeof expected_word);
		fprintf(stderr, FIXTURE_NEXT_WIDE_NAME " case=%d down=%d mode=%d seeded=%d bits=%016llx/%016llx errno=%d/%d flags=%d/%d round=%d/%d\n",
			index, down, mode, seeded, (unsigned long long)actual_word, (unsigned long long)expected_word,
			actual_errno, expected_errno, actual_flags, expected_flags, actual_round, expected_round);
#endif
	}
	if (valid) context->seen[operation][mode][seeded][index] = true;
	return valid;
}

// Require every intended operation/mode/seed/input tuple once, or the first complete tuple on early return.
static inline bool next_complete(fixture_next_context *context, bool early) {
	for (int operation = 0; operation < 4; ++operation) {
		for (int mode = 0; mode < 4; ++mode) {
			for (int seeded = 0; seeded < 2; ++seeded) {
				for (int index = 0; index < next_case_count; ++index) {
					bool required = operation >= next_first_operation && (!early || (mode == 0 && seeded == 0 && index == 0));
					if (context->seen[operation][mode][seeded][index] != required) return false;
				}
			}
		}
	}
	return true;
}

// Check allocation and environment restoration after forced failure, ordinary return and early return.
static inline bool next_clean(int drops) {
	return next_live == 0 && next_drops == drops && next_restores == drops && next_bad_restore == 0;
}
#endif

#if defined(__linux__) && defined(__GLIBC__)
// Supply an ordinary native narrow value for feature-selection clients without depending on neighbor declarations.
static inline _Float32 next_selection32(void) { return (_Float32)0.0f; }

// Supply the exact native wide value class for the corresponding feature-selection client.
static inline _Float64 next_selection64(void) { return (_Float64)0.0; }

// Produce an actual Float32x for profile clients without depending on neighbor declarations.
static inline _Float32x next_selection32x(void) { return (_Float32x)0.0; }

// Produce a native Float64x for feature-selection clients without depending on the neighbor declarations.
static inline _Float64x next_selection64x(void) { return (_Float64x)0.0L; }
#endif

#if defined(__linux__)
// Produce native Float128 values for profile clients without depending on neighbor declarations.
static inline _Float128 next_selection128(void) { return (_Float128)0.0L; }
#endif
