// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <errno.h>
#include <locale.h>
#include <math.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#if defined(__APPLE__)
typedef int fixture_width;
#else
typedef size_t fixture_width;
#endif

_Static_assert(_Generic((MB_CUR_MAX), fixture_width: 1, default: 0), "native MB_CUR_MAX type");

// Compare each Wove read against an independent expansion in the active locale.
static inline bool fixture_width_matches(fixture_width width)
{
	return width == MB_CUR_MAX;
}

// Compare command processor availability without assuming the native nonzero value.
static inline bool fixture_system_available(int actual)
{
	return (actual != 0) == (system(NULL) != 0);
}

// Try the installed spellings for a UTF-8 locale within this test process.
static inline bool fixture_multibyte_locale(void)
{
	static const char *const candidates[] = {"C.UTF-8", "C.utf8", "en_US.UTF-8", "UTF-8", ""};
	// A recognized locale must actually change the multibyte limit.
	for (size_t i = 0; i < sizeof(candidates) / sizeof(candidates[0]); i++) {
		if (setlocale(LC_CTYPE, candidates[i]) != NULL && MB_CUR_MAX > 1) {
			return true;
		}
	}
	return false;
}

// Restore the default locale and confirm its single-byte limit.
static inline bool fixture_c_locale(void)
{
	return setlocale(LC_CTYPE, "C") != NULL && MB_CUR_MAX == 1;
}

_Static_assert(_Generic(&strtold, long double (*)(const char *, char **): 1, default: 0),
	"native strtold prototype");

// Compare each installed bridge form with an independent native conversion.
static inline bool fixture_strtold_matches(const char *text, long double with_end,
	long double without_end, char *position, uint32_t expected_position, int32_t with_errno, int32_t without_errno)
{
	char *end = NULL;
	errno = 0;
	long double expected = strtold(text, &end);
	int expected_errno = errno;
	errno = 0;
	long double expected_without = strtold(text, NULL);
	return position == end && position == text + expected_position && with_errno == expected_errno && without_errno == errno
		&& with_end == expected && !!signbit(with_end) == !!signbit(expected)
		&& without_end == expected_without && !!signbit(without_end) == !!signbit(expected_without);
}

_Static_assert(_Generic(&strtof, float (*)(const char *, char **): 1, default: 0),
	"native strtof prototype");

// Compare both float bridge forms with independent native conversions.
static inline bool fixture_strtof_matches(const char *text, float with_end,
	float without_end, char *position, uint32_t expected_position, int32_t with_errno, int32_t without_errno)
{
	char *end = NULL;
	errno = 0;
	float expected = strtof(text, &end);
	int expected_errno = errno;
	errno = 0;
	float expected_without = strtof(text, NULL);
	return position == end && position == text + expected_position && with_errno == expected_errno && without_errno == errno
		&& with_end == expected && !!signbit(with_end) == !!signbit(expected)
		&& without_end == expected_without && !!signbit(without_end) == !!signbit(expected_without);
}

_Static_assert(_Generic(&strtod, double (*)(const char *, char **): 1, default: 0),
	"native strtod prototype");

// Compare both double bridge forms with independent native conversions.
static inline bool fixture_strtod_matches(const char *text, double with_end,
	double without_end, char *position, uint32_t expected_position, int32_t with_errno, int32_t without_errno)
{
	char *end = NULL;
	errno = 0;
	double expected = strtod(text, &end);
	int expected_errno = errno;
	errno = 0;
	double expected_without = strtod(text, NULL);
	return position == end && position == text + expected_position && with_errno == expected_errno && without_errno == errno
		&& with_end == expected && !!signbit(with_end) == !!signbit(expected)
		&& without_end == expected_without && !!signbit(without_end) == !!signbit(expected_without);
}

_Static_assert(_Generic(&strtol, long (*)(const char *, char **, int): 1, default: 0),
	"native strtol prototype");
_Static_assert(_Generic(&strtoll, long long (*)(const char *, char **, int): 1, default: 0),
	"native strtoll prototype");
_Static_assert(_Generic(&strtoul, unsigned long (*)(const char *, char **, int): 1, default: 0),
	"native strtoul prototype");
_Static_assert(_Generic(&strtoull, unsigned long long (*)(const char *, char **, int): 1, default: 0),
	"native strtoull prototype");

// Compare both signed bridge forms after the exact native calls.
static inline bool fixture_signed_matches(const char *text, int32_t base, int64_t with_end,
	int64_t without_end, char *position, int32_t with_errno, int32_t without_errno,
	int32_t expected_position, int32_t required_errno, bool long_long)
{
	char *end = NULL;
	errno = 0;
	int64_t expected = long_long ? strtoll(text, &end, base) : strtol(text, &end, base);
	int expected_errno = errno;
	errno = 0;
	int64_t expected_without = long_long ? strtoll(text, NULL, base) : strtol(text, NULL, base);
	// Negative expectations leave the position or errno to the active C header and library.
	return position == end && (expected_position < 0 || position == text + expected_position)
		&& with_errno == expected_errno && without_errno == errno
		&& (required_errno < 0 || (with_errno == required_errno && without_errno == required_errno))
		&& with_end == expected && without_end == expected_without;
}

// Compare both unsigned bridge forms after the exact native calls.
static inline bool fixture_unsigned_matches(const char *text, int32_t base, uint64_t with_end,
	uint64_t without_end, char *position, int32_t with_errno, int32_t without_errno,
	int32_t expected_position, int32_t required_errno, bool long_long)
{
	char *end = NULL;
	errno = 0;
	uint64_t expected = long_long ? strtoull(text, &end, base) : strtoul(text, &end, base);
	int expected_errno = errno;
	errno = 0;
	uint64_t expected_without = long_long ? strtoull(text, NULL, base) : strtoul(text, NULL, base);
	// Negative expectations leave the position or errno to the active C header and library.
	return position == end && (expected_position < 0 || position == text + expected_position)
		&& with_errno == expected_errno && without_errno == errno
		&& (required_errno < 0 || (with_errno == required_errno && without_errno == required_errno))
		&& with_end == expected && without_end == expected_without;
}

_Static_assert(_Generic(&div, div_t (*)(int, int): 1, default: 0), "div type");
_Static_assert(_Generic(((div_t *)0)->quot, int: 1, default: 0), "div_t quotient type");
_Static_assert(_Generic(((div_t *)0)->rem, int: 1, default: 0), "div_t remainder type");
_Static_assert(sizeof(div_t) == 2 * sizeof(int), "div_t size");
_Static_assert(_Alignof(div_t) == _Alignof(int), "div_t alignment");
_Static_assert(offsetof(div_t, quot) == 0, "div_t quotient offset");
_Static_assert(offsetof(div_t, rem) == sizeof(int), "div_t remainder offset");

// Compare the complete record received from Wove with a direct div call.
static inline bool fixture_div_matches(const div_t *observed, int numerator, int denominator)
{
	div_t native = div(numerator, denominator);
	return observed->quot == native.quot && observed->rem == native.rem;
}

_Static_assert(_Generic(&ldiv, ldiv_t (*)(long, long): 1, default: 0), "ldiv type");
_Static_assert(_Generic(((ldiv_t *)0)->quot, long: 1, default: 0), "ldiv_t quotient type");
_Static_assert(_Generic(((ldiv_t *)0)->rem, long: 1, default: 0), "ldiv_t remainder type");
_Static_assert(sizeof(ldiv_t) == 2 * sizeof(long), "ldiv_t size");
_Static_assert(_Alignof(ldiv_t) == _Alignof(long), "ldiv_t alignment");
_Static_assert(offsetof(ldiv_t, quot) == 0, "ldiv_t quotient offset");
_Static_assert(offsetof(ldiv_t, rem) == sizeof(long), "ldiv_t remainder offset");

// Compare the complete record received from Wove with a direct ldiv call.
static inline bool fixture_ldiv_matches(const ldiv_t *observed, long numerator, long denominator)
{
	ldiv_t native = ldiv(numerator, denominator);
	return observed->quot == native.quot && observed->rem == native.rem;
}

_Static_assert(_Generic(&lldiv, lldiv_t (*)(long long, long long): 1, default: 0), "lldiv type");
_Static_assert(_Generic(((lldiv_t *)0)->quot, long long: 1, default: 0), "lldiv_t quotient type");
_Static_assert(_Generic(((lldiv_t *)0)->rem, long long: 1, default: 0), "lldiv_t remainder type");
_Static_assert(sizeof(lldiv_t) == 2 * sizeof(long long), "lldiv_t size");
_Static_assert(_Alignof(lldiv_t) == _Alignof(long long), "lldiv_t alignment");
_Static_assert(offsetof(lldiv_t, quot) == 0, "lldiv_t quotient offset");
_Static_assert(offsetof(lldiv_t, rem) == sizeof(long long), "lldiv_t remainder offset");

// Compare the complete record received from Wove with a direct lldiv call.
static inline bool fixture_lldiv_matches(const lldiv_t *observed, long long numerator, long long denominator)
{
	lldiv_t native = lldiv(numerator, denominator);
	return observed->quot == native.quot && observed->rem == native.rem;
}

_Static_assert(_Generic(&labs, long (*)(long): 1, default: 0), "labs type");
_Static_assert(_Generic(&llabs, long long (*)(long long): 1, default: 0), "llabs type");

// Compare the Wove long result with the native libc call.
static inline bool fixture_labs_matches(long input, long observed)
{
	return observed == labs(input);
}

// Compare the Wove long long result with the native libc call.
static inline bool fixture_llabs_matches(long long input, long long observed)
{
	return observed == llabs(input);
}

_Static_assert(_Generic(&atoi, int (*)(const char *): 1, default: 0), "native atoi prototype");
_Static_assert(_Generic(&atol, long (*)(const char *): 1, default: 0), "native atol prototype");
_Static_assert(_Generic(&atoll, long long (*)(const char *): 1, default: 0), "native atoll prototype");
_Static_assert(_Generic(&atof, double (*)(const char *): 1, default: 0), "native atof prototype");

// Compare the converted value with a direct C int conversion.
static inline bool fixture_atoi_matches(const char *text, int result)
{
	return result == atoi(text);
}

// Keep the two wide results in their original and distinct C types.
static inline bool fixture_atol_atoll_match(const char *text, long wide, long long wider)
{
	return wide == atol(text) && wider == atoll(text);
}

// Compare the double result and its sign, including negative zero.
static inline bool fixture_atof_matches(const char *text, double result)
{
	double expected = atof(text);
	return result == expected && !!signbit(result) == !!signbit(expected);
}

_Static_assert(_Generic(&rand, int (*)(void): 1, default: 0), "native rand prototype");
_Static_assert(_Generic(&srand, void (*)(unsigned int): 1, default: 0), "native srand prototype");
_Static_assert(_Generic((RAND_MAX), int: 1, default: 0), "native RAND_MAX type");

// Read the inclusive range bound defined by the active stdlib header.
static inline int fixture_rand_max(void)
{
	return RAND_MAX;
}

// Compare three consecutive results after reseeding the native generator.
static inline bool fixture_rand_sequence_matches(unsigned int seed, int first, int second, int third)
{
	srand(seed);
	return first == rand() && second == rand() && third == rand()
		&& first >= 0 && first <= RAND_MAX && second >= 0 && second <= RAND_MAX
		&& third >= 0 && third <= RAND_MAX;
}

// Only the externally selected visible profiles compile the rand_r oracle.
#if defined(WOVE_TEST_STDLIB_RAND_R)
_Static_assert(_Generic(&rand_r, int (*)(unsigned int *): 1, default: 0), "native rand_r prototype");

// Compare the result and the updated caller seed of one independent native step.
static inline bool fixture_rand_r_step_matches(unsigned int initial, int result, unsigned int updated)
{
	int expected = rand_r(&initial);
	return result == expected && initial == updated && result >= 0 && result <= RAND_MAX;
}
#endif

// Assert the visible functions keep the native result and seed types.
#if defined(WOVE_TEST_STDLIB_BSD_RANDOM)
_Static_assert(_Generic(&random, long (*)(void): 1, default: 0), "native random prototype");
_Static_assert(_Generic(&srandom, void (*)(unsigned int): 1, default: 0), "native srandom prototype");

// Compare a reseeded sequence and its inclusive range with direct C.
static inline bool fixture_bsd_random_sequence_matches(unsigned int seed, long first, long second, long third)
{
	srandom(seed);
	return first == random() && second == random() && third == random()
		&& first >= 0 && first <= 2147483647L && second >= 0 && second <= 2147483647L
		&& third >= 0 && third <= 2147483647L;
}

// Reproduce the calls in order so libc decides which operations share state.
static inline bool fixture_bsd_random_interleaving_matches(int initial, long first,
	int after_srandom, long after_srand, int last)
{
	srand(17);
	srandom(29);
	int expected_initial = rand();
	long expected_first = random();
	srandom(53);
	int expected_after_srandom = rand();
	srand(71);
	long expected_after_srand = random();
	int expected_last = rand();
	return initial == expected_initial && first == expected_first && after_srandom == expected_after_srandom
		&& after_srand == expected_after_srand && last == expected_last;
}
#endif

// Assert the exact device reseeding declaration where the profile exposes it.
#if defined(WOVE_TEST_STDLIB_SRANDOMDEV)
_Static_assert(_Generic(&srandomdev, void (*)(void): 1, default: 0), "native srandomdev prototype");

// Check the result range after device reseeding without comparing random samples.
static inline bool fixture_srandomdev_result_valid(long result)
{
	return result >= 0 && result <= 2147483647L;
}
#endif

// Compile the native rand48 oracle only when the feature profile exposes it.
#if defined(WOVE_TEST_STDLIB_RAND48)
_Static_assert(_Generic(&drand48, double (*)(void): 1, default: 0), "native drand48 prototype");
_Static_assert(_Generic(&lrand48, long (*)(void): 1, default: 0), "native lrand48 prototype");
_Static_assert(_Generic(&mrand48, long (*)(void): 1, default: 0), "native mrand48 prototype");
_Static_assert(_Generic(&srand48, void (*)(long): 1, default: 0), "native srand48 prototype");

// Replay the interleaving in order and compare the exact native results and ranges.
static inline bool fixture_rand48_sequence_matches(long seed, double first, long second, long third, long fourth,
	double fifth, long sixth)
{
	srand48(seed);
	double expected_first = drand48();
	long expected_second = lrand48();
	long expected_third = mrand48();
	long expected_fourth = mrand48();
	double expected_fifth = drand48();
	long expected_sixth = lrand48();
	return first == expected_first && second == expected_second && third == expected_third
		&& fourth == expected_fourth && fifth == expected_fifth && sixth == expected_sixth
		&& first >= 0.0 && first < 1.0 && fifth >= 0.0 && fifth < 1.0
		&& second >= 0 && second <= 2147483647L && sixth >= 0 && sixth <= 2147483647L
		&& third >= (-2147483647L - 1L) && third <= 2147483647L
		&& fourth >= (-2147483647L - 1L) && fourth <= 2147483647L;
}
#endif

// Compile the caller-state oracle only where the native profile exposes rand48.
#if defined(WOVE_TEST_STDLIB_RAND48_STATE)
_Static_assert(_Generic(&erand48, double (*)(unsigned short *): 1, default: 0), "native erand48 prototype");
_Static_assert(_Generic(&nrand48, long (*)(unsigned short *): 1, default: 0), "native nrand48 prototype");
_Static_assert(_Generic(&jrand48, long (*)(unsigned short *): 1, default: 0), "native jrand48 prototype");

// Compare all three words after a direct native state update.
static inline bool fixture_rand48_words_match(const unsigned short expected[3], const unsigned short actual[3])
{
	return expected[0] == actual[0] && expected[1] == actual[1] && expected[2] == actual[2];
}

// Compare the double result and the updated state of a single native step.
static inline bool fixture_erand48_matches(unsigned short expected[3], const unsigned short actual[3], double value)
{
	double native = erand48(expected);
	return value == native && value >= 0.0 && value < 1.0 && fixture_rand48_words_match(expected, actual);
}

// Check the nonnegative native long and the updated state.
static inline bool fixture_nrand48_matches(unsigned short expected[3], const unsigned short actual[3], long value)
{
	long native = nrand48(expected);
	return value == native && value >= 0 && value <= 2147483647L && fixture_rand48_words_match(expected, actual);
}

// Check the signed native long and the updated state.
static inline bool fixture_jrand48_matches(unsigned short expected[3], const unsigned short actual[3], long value)
{
	long native = jrand48(expected);
	return value == native && value >= (-2147483647L - 1L) && value <= 2147483647L
		&& fixture_rand48_words_match(expected, actual);
}
#endif

// Compile the custom-configuration oracle only for visible native profiles.
#if defined(WOVE_TEST_STDLIB_LCONG48) || defined(WOVE_TEST_STDLIB_SEED48) || defined(WOVE_TEST_STDLIB_RAND48_ARRAYS)
_Static_assert(_Generic(&lcong48, void (*)(unsigned short *): 1, default: 0), "native lcong48 prototype");

// Give each variant a distinct 48-bit state, multiplier, and addend.
static inline void fixture_lcong48_load(int variant, unsigned short output[7])
{
	static const unsigned short configurations[2][7] = {
		{ 0x330e, 0x1234, 0x5678, 0x0001, 0x0000, 0x0000, 0x0001 },
		{ 0xbeef, 0x8844, 0x3377, 0x6dcb, 0x1234, 0x0009, 0x00e7 },
	};
	const unsigned short *words = configurations[variant != 0];

	// Initialize only the seven words consumed by libc.
	for (size_t index = 0; index < 7; ++index) {
		output[index] = words[index];
	}
}

// Replay custom and reset draws in the same order using the direct C calls.
static inline bool fixture_lcong48_matches(int variant, const unsigned short input[7], double fraction,
	long nonnegative, long caller_result, long signed_result, double reset_fraction, long reset_signed)
{
	unsigned short configuration[7];
	fixture_lcong48_load(variant, configuration);

	// Check the original caller words before replaying the configuration.
	for (size_t index = 0; index < 7; ++index) {
		if (input[index] != configuration[index]) { return false; }
	}

	lcong48(configuration);
	double native_fraction = drand48();
	long native_nonnegative = lrand48();
	unsigned short caller_state[3] = { 0xabcd, 0x5678, 0x1234 };
	long native_caller = jrand48(caller_state);
	long native_signed = mrand48();
	srand48(-12345L);
	double native_reset_fraction = drand48();
	long native_reset_signed = mrand48();
	return fraction == native_fraction && nonnegative == native_nonnegative && caller_result == native_caller
		&& signed_result == native_signed && reset_fraction == native_reset_fraction && reset_signed == native_reset_signed;
}
#endif

// Exercise seed48 only under profiles that expose the SVID RNG family.
#if defined(WOVE_TEST_STDLIB_SEED48)
_Static_assert(_Generic(&seed48, unsigned short *(*)(unsigned short *): 1, default: 0), "native seed48 prototype");

// Compare all words in one native state without relying on its address.
static inline bool fixture_seed48_words_match(const unsigned short first[3], const unsigned short second[3])
{
	return first[0] == second[0] && first[1] == second[1] && first[2] == second[2];
}

// Replay both calls, copying the native static result before it can be overwritten.
static inline bool fixture_seed48_matches(const unsigned short state_a[3], const unsigned short state_b[3],
	const unsigned short previous_a[3], const unsigned short previous_b[3],
	double fraction_a, long long_a, long signed_a, double fraction_b, long long_b, long signed_b)
{
	unsigned short input_a[3] = { 42330, 23456, 45678 };
	unsigned short input_b[3] = { 7654, 19283, 41526 };
	unsigned short configuration[7];
	fixture_lcong48_load(0, configuration);

	lcong48(configuration);
	const unsigned short *native_a = seed48(input_a);
	unsigned short saved_a[3] = { native_a[0], native_a[1], native_a[2] };
	double native_fraction_a = drand48();
	long native_long_a = lrand48();
	long native_signed_a = mrand48();
	const unsigned short *native_b = seed48(input_b);
	unsigned short saved_b[3] = { native_b[0], native_b[1], native_b[2] };
	double native_fraction_b = drand48();
	long native_long_b = lrand48();
	long native_signed_b = mrand48();

	// Install the published default parameters explicitly for an independent reset check.
	unsigned short default_parameters[7] = { 42330, 23456, 45678, 0xe66d, 0xdeec, 0x0005, 0x000b };
	lcong48(default_parameters);
	double default_fraction = drand48();
	long default_long = lrand48();
	long default_signed = mrand48();
	return fixture_seed48_words_match(input_a, state_a) && fixture_seed48_words_match(input_b, state_b)
		&& fixture_seed48_words_match(saved_a, configuration) && fixture_seed48_words_match(saved_a, previous_a)
		&& fixture_seed48_words_match(saved_b, previous_b) && !fixture_seed48_words_match(saved_a, saved_b)
		&& fraction_a == native_fraction_a && long_a == native_long_a && signed_a == native_signed_a
		&& fraction_a == default_fraction && long_a == default_long && signed_a == default_signed
		&& fraction_b == native_fraction_b && long_b == native_long_b && signed_b == native_signed_b;
}
#endif

// Exercise the opaque reentrant generator where the effective header defines it.
#if defined(WOVE_TEST_STDLIB_RAND48_REENTRANT)
#define WOVE_TEST_RAND48R_EXACT(function, signature) \
	_Static_assert(_Generic(&(function), signature: 1, default: 0), "native rand48_r prototype")
WOVE_TEST_RAND48R_EXACT(srand48_r, int (*)(long, struct drand48_data *));
WOVE_TEST_RAND48R_EXACT(drand48_r, int (*)(struct drand48_data *, double *));
WOVE_TEST_RAND48R_EXACT(lrand48_r, int (*)(struct drand48_data *, long *));
WOVE_TEST_RAND48R_EXACT(mrand48_r, int (*)(struct drand48_data *, long *));
#undef WOVE_TEST_RAND48R_EXACT

static struct drand48_data fixture_rand48r_states[2];

// Compare a fresh Wove allocation with a native zero-initialized state.
static inline bool fixture_rand48r_zero_matches(int status, double result)
{
	struct drand48_data state = {0};
	double expected;
	int native_status = drand48_r(&state, &expected);
	return native_status == 0 && status == native_status && result == expected;
}

// Seed both independent native controls and preserve each status.
static inline bool fixture_rand48r_seed_matches(long first_seed, long second_seed,
	int first_status, int second_status)
{
	int native_first = srand48_r(first_seed, &fixture_rand48r_states[0]);
	int native_second = srand48_r(second_seed, &fixture_rand48r_states[1]);
	return native_first == 0 && native_second == 0 && first_status == native_first && second_status == native_second;
}

// Advance only the selected native control and compare its floating-point output.
static inline bool fixture_rand48r_fraction_matches(int index, int status, double result)
{
	double expected;
	int native_status = drand48_r(&fixture_rand48r_states[index], &expected);
	return native_status == 0 && status == native_status && result == expected;
}

// Compare the matching status and nonnegative native long from the selected state.
static inline bool fixture_rand48r_nonnegative_matches(int index, int status, long result)
{
	long expected;
	int native_status = lrand48_r(&fixture_rand48r_states[index], &expected);
	return native_status == 0 && status == native_status && result == expected;
}

// Compare the signed native long and its original status from the selected state.
static inline bool fixture_rand48r_signed_matches(int index, int status, long result)
{
	long expected;
	int native_status = mrand48_r(&fixture_rand48r_states[index], &expected);
	return native_status == 0 && status == native_status && result == expected;
}

// Replay process-wide draws without any operations on the private state records.
static inline bool fixture_rand48r_process_matches(long before_seed, long after_seed,
	double before_fraction, long before_long, long after_signed)
{
	srand48(before_seed);
	double native_fraction = drand48();
	long native_long = lrand48();
	srand48(after_seed);
	long native_signed = mrand48();
	return before_fraction == native_fraction && before_long == native_long && after_signed == native_signed;
}
#endif

// Activate the independent controls only where the native extensions are selected.
#if defined(WOVE_TEST_STDLIB_RAND48_ARRAYS)
#define WOVE_TEST_RAND48R_EXACT(function, signature) \
	_Static_assert(_Generic(&(function), signature: 1, default: 0), "native rand48_r array prototype")
WOVE_TEST_RAND48R_EXACT(erand48_r, int (*)(unsigned short *, struct drand48_data *, double *));
WOVE_TEST_RAND48R_EXACT(nrand48_r, int (*)(unsigned short *, struct drand48_data *, long *));
WOVE_TEST_RAND48R_EXACT(jrand48_r, int (*)(unsigned short *, struct drand48_data *, long *));
WOVE_TEST_RAND48R_EXACT(seed48_r, int (*)(unsigned short *, struct drand48_data *));
WOVE_TEST_RAND48R_EXACT(lcong48_r, int (*)(unsigned short *, struct drand48_data *));
#undef WOVE_TEST_RAND48R_EXACT

static const unsigned short fixture_rand48ra_inputs[4][3] = {
	{ 15339, 18341, 61387 }, { 64732, 42197, 60378 },
	{ 19478, 23761, 47683 }, { 60523, 58431, 12087 },
};
static struct drand48_data fixture_rand48ra_states[2];
static unsigned short fixture_rand48ra_words[2][3];

// Load an independent copy of the initial caller words or the later seed.
static inline void fixture_rand48ra_load_words(int index, unsigned short output[3])
{
	// Initialize each native word in the declared prefix.
	for (size_t position = 0; position < 3; ++position) {
		output[position] = fixture_rand48ra_inputs[index][position];
	}
}

// Compare every active word, including positions whose high bits are populated.
static inline bool fixture_rand48ra_words_match(const unsigned short *actual, const unsigned short *expected, size_t count)
{
	// Confirm that each word has the exact native value at the same position.
	for (size_t position = 0; position < count; ++position) {
		if (actual[position] != expected[position]) { return false; }
	}
	return true;
}

// Set up one direct C control using the matching custom generator parameters.
static inline bool fixture_rand48ra_config_matches(int index, int status, const unsigned short input[7])
{
	unsigned short config[7];
	fixture_lcong48_load(index, config);
	bool unchanged = fixture_rand48ra_words_match(input, config, 7);
	fixture_rand48ra_load_words(index, fixture_rand48ra_words[index]);
	int expected = lcong48_r(config, &fixture_rand48ra_states[index]);
	return expected == 0 && status == expected && unchanged;
}

// Reseed one control, leaving the other control and both caller arrays alone.
static inline bool fixture_rand48ra_seed_matches(int index, int status, const unsigned short input[3])
{
	unsigned short seed[3];
	fixture_rand48ra_load_words(index + 2, seed);
	bool unchanged = fixture_rand48ra_words_match(input, seed, 3);
	int expected = seed48_r(seed, &fixture_rand48ra_states[index]);
	return expected == 0 && status == expected && unchanged;
}

// Verify the state internal to the opaque record independently of the caller words.
static inline bool fixture_rand48ra_internal_matches(int index, int status, double result)
{
	double expected;
	int native_status = drand48_r(&fixture_rand48ra_states[index], &expected);
	return native_status == 0 && status == native_status && result == expected;
}

// Compare the original status, output, and all three caller words with direct erand48_r.
static inline bool fixture_rand48ra_fraction_matches(int index, int status, double result, const unsigned short words[3])
{
	double expected;
	unsigned short *native_words = fixture_rand48ra_words[index];
	int native_status = erand48_r(native_words, &fixture_rand48ra_states[index], &expected);
	return native_status == 0 && status == native_status && result == expected
		&& fixture_rand48ra_words_match(words, native_words, 3);
}

// Compare the nonnegative output and updated caller prefix with direct nrand48_r.
static inline bool fixture_rand48ra_nonnegative_matches(int index, int status, long result, const unsigned short words[3])
{
	long expected;
	unsigned short *native_words = fixture_rand48ra_words[index];
	int native_status = nrand48_r(native_words, &fixture_rand48ra_states[index], &expected);
	return native_status == 0 && status == native_status && result == expected
		&& fixture_rand48ra_words_match(words, native_words, 3);
}

// Compare the signed output and updated caller prefix with direct jrand48_r.
static inline bool fixture_rand48ra_signed_matches(int index, int status, long result, const unsigned short words[3])
{
	long expected;
	unsigned short *native_words = fixture_rand48ra_words[index];
	int native_status = jrand48_r(native_words, &fixture_rand48ra_states[index], &expected);
	return native_status == 0 && status == native_status && result == expected
		&& fixture_rand48ra_words_match(words, native_words, 3);
}
#endif

#if defined(__linux__) && (defined(WOVE_TEST_NATIVE_PARSE) || defined(WOVE_TEST_NATIVE_PARSE_F32X) || defined(WOVE_TEST_NATIVE_PARSE_F64X) || defined(WOVE_TEST_NATIVE_PARSE_F128))
#include <fenv.h>
#include <stdio.h>
#include <string.h>

#if defined(WOVE_TEST_NATIVE_PARSE_F64X) || defined(WOVE_TEST_NATIVE_PARSE_F128)
// Native extended inputs cover binary128 boundaries along with the existing Float64x formats.
static const char *const fixture_parse_cases[] = {
	"",
	" ",
	" -?",
	"42",
	"+17.5",
	"-0",
	"0",
	"  -12.75tail",
	"0x1.0000000000000002p0",
	"0x1.0000000000000000000000000001p0",
	"1.0000000000000000000542101086242752217003726400434970855712890625",
	"0x1.00000000000000000000000000008p0",
	"0x1p-16445",
	"-0x1p-16445",
	"0x1p-16494",
	"-0x1p-16494",
	"0x1p-16382",
	"-0x1p-16382",
	"0x1.fffffffffffffffep16383",
	"0x1.ffffffffffffffffffffffffffffp16383",
	"0x1.fffffffffffffffcp16383",
	"1e99999",
	"-1e99999",
	"1e-99999",
	"-1e-99999",
	"inf",
	"-INFINITY",
	"nan",
	"nan(0x1234)",
	"-nan(0x42)",
	"3.25trailing",
};
#else
static const char *const fixture_parse_cases[] = {
	"", " ", " -?", "42", "+17.5", "-0", "0", "  -12.75tail",
	"0x1.000002p0", "0x1.0000000000001p0", "1.000000059604644775390625",
	"1.00000000000000011102230246251565404236316680908203125",
	"0x1p-149", "-0x1p-149", "0x1.fffffep-127", "0x1p-126",
	"0x1p-1074", "-0x1p-1074", "0x1p-1022", "0x1.fffffep127",
	"0x1.fffffffffffffp1023", "1e99999", "-1e99999", "1e-99999", "-1e-99999",
	"inf", "-INFINITY", "nan", "nan(0x1234)", "-nan(0x42)", "3.25trailing"
};
#endif
enum { fixture_parse_count = sizeof(fixture_parse_cases) / sizeof(fixture_parse_cases[0]) };
static const int fixture_parse_modes[] = { FE_TONEAREST, FE_DOWNWARD, FE_UPWARD, FE_TOWARDZERO };
static _Float32 (* volatile fixture_parse32_native)(const char *, char **) = strtof32;
#if defined(WOVE_TEST_NATIVE_PARSE_F128)
#include "float128.h"
// Preserve actual native Float128 parser/neighbor calls and complete binary128 semantics.
typedef _Float128 fixture_parse_wide;
static fixture_parse_wide (* volatile fixture_parse64_native)(const char *, char **) = strtof128;
enum { fixture_parse_first_width = 1 };
#define FIXTURE_PARSE_UP nextupf128
#define FIXTURE_PARSE_DOWN nextdownf128
#define FIXTURE_PARSE_WIDE_SAME fixture_f128_same
#define FIXTURE_PARSE_WIDE_STORAGE fixture_f128_storage
#define FIXTURE_PARSE_WIDE_CONTROL fixture_f128_comparison_control
#define FIXTURE_PARSE_WIDE_DUMP fixture_f128_dump
#elif defined(WOVE_TEST_NATIVE_PARSE_F64X)
#include "float64x.h"
// Use actual Float64x parser/neighbor calls with target-aware semantic comparison.
typedef _Float64x fixture_parse_wide;
static fixture_parse_wide (* volatile fixture_parse64_native)(const char *, char **) = strtof64x;
enum { fixture_parse_first_width = 1 };
#define FIXTURE_PARSE_UP nextupf64x
#define FIXTURE_PARSE_DOWN nextdownf64x
#define FIXTURE_PARSE_WIDE_SAME fixture_f64x_same
#define FIXTURE_PARSE_WIDE_STORAGE fixture_f64x_storage
#define FIXTURE_PARSE_WIDE_CONTROL fixture_f64x_comparison_control
#define FIXTURE_PARSE_WIDE_DUMP fixture_f64x_dump
#elif defined(WOVE_TEST_NATIVE_PARSE_F32X)
// Instantiate the existing value-only recipe with the exact native Float32x parser and neighbors.
typedef _Float32x fixture_parse_wide;
static fixture_parse_wide (* volatile fixture_parse64_native)(const char *, char **) = strtof32x;
enum { fixture_parse_first_width = 1 };
#define FIXTURE_PARSE_UP nextupf32x
#define FIXTURE_PARSE_DOWN nextdownf32x
#else
typedef _Float64 fixture_parse_wide;
static fixture_parse_wide (* volatile fixture_parse64_native)(const char *, char **) = strtof64;
enum { fixture_parse_first_width = 0 };
#define FIXTURE_PARSE_UP nextupf64
#define FIXTURE_PARSE_DOWN nextdownf64
#endif

// Compare wide semantic representation separately from any indeterminate ABI padding.
static inline bool parse_same_wide(const void *actual, const void *expected, size_t size)
{
#if defined(WOVE_TEST_NATIVE_PARSE_F64X) || defined(WOVE_TEST_NATIVE_PARSE_F128)
	if (size == sizeof(fixture_parse_wide)) { return FIXTURE_PARSE_WIDE_SAME(actual, expected); }
#endif
	return memcmp(actual, expected, size) == 0;
}

typedef struct fixture_parse_context {
	fenv_t original_env, quiet_env;
	locale_t original_locale, private_locale;
	int original_errno, original_round, original_flags, original_traps;
	int mode, seeded;
	bool env_saved, locale_active;
	bool seen[2][4][2][fixture_parse_count];
} fixture_parse_context;
static int fixture_parse_live, fixture_parse_drops, fixture_parse_restores;

// Restore the caller's thread locale, errno and full floating-point environment on every owner exit.
static inline void parse_drop(fixture_parse_context *context)
{
	bool restored = true;
	// Restore the original locale before releasing the privately allocated one.
	if (context->locale_active) {
		restored = uselocale(context->original_locale) != (locale_t)0
			&& uselocale((locale_t)0) == context->original_locale;
	}
	// A partial setup can own a locale even if activating it failed.
	if (context->private_locale != (locale_t)0) {
		freelocale(context->private_locale);
	}
	// Only a successfully captured environment may be restored.
	if (context->env_saved) {
		restored = fesetenv(&context->original_env) == 0 && restored;
		restored = restored && fegetround() == context->original_round
			&& fetestexcept(FE_ALL_EXCEPT) == context->original_flags
			&& fegetexcept() == context->original_traps;
	}
	int saved_errno = context->original_errno;
	fixture_parse_drops++;
	fixture_parse_restores += restored;
	fixture_parse_live--;
	free(context);
	errno = saved_errno;
}

// Hold exceptions and use a private C locale while retaining the caller state for cleanup.
static inline fixture_parse_context *parse_new(int fail)
{
	int saved_errno = errno;
	fixture_parse_context *context = calloc(1, sizeof(*context));
	// Allocation failure must preserve the same errno ownership contract.
	if (context == NULL) {
		errno = saved_errno;
		return NULL;
	}
	fixture_parse_live++;
	context->original_errno = saved_errno;
	context->original_round = fegetround();
	context->original_flags = fetestexcept(FE_ALL_EXCEPT);
	context->original_traps = fegetexcept();
	context->original_locale = uselocale((locale_t)0);
	// Capture the original environment before any temporary exception state is established.
	if (feholdexcept(&context->original_env) != 0) {
		parse_drop(context);
		return NULL;
	}
	context->env_saved = true;
	context->private_locale = newlocale(LC_NUMERIC_MASK | LC_CTYPE_MASK, "C", (locale_t)0);
	// Native locale failure follows the same partial-owner cleanup path.
	if (context->private_locale == (locale_t)0 || uselocale(context->private_locale) == (locale_t)0) {
		parse_drop(context);
		return NULL;
	}
	context->locale_active = true;
	// Force failure only after both temporary environments are owned.
	if (fegetenv(&context->quiet_env) != 0 || fail != 0) {
		parse_drop(context);
		return NULL;
	}
#if defined(WOVE_TEST_NATIVE_PARSE_F64X) || defined(WOVE_TEST_NATIVE_PARSE_F128)
	if (!FIXTURE_PARSE_WIDE_STORAGE() || !FIXTURE_PARSE_WIDE_CONTROL()) { parse_drop(context); return NULL; }
#endif
	errno = saved_errno;
	return context;
}

// Establish identical rounding, sticky flags and sentinel errno for actual and reference calls.
static inline bool parse_prepare(fixture_parse_context *context, int mode, int seeded)
{
	context->mode = mode;
	context->seeded = seeded;
	// Mode and seed indices come from the bounded Wove test loops.
	if (mode < 0 || mode >= 4 || seeded < 0 || seeded >= 2
		|| fesetenv(&context->quiet_env) != 0 || fesetround(fixture_parse_modes[mode]) != 0) {
		return false;
	}
	// Existing sticky flags must survive both ordinary parsing and range errors.
	if (seeded != 0 && feraiseexcept(FE_DIVBYZERO | FE_INEXACT) != 0) {
		return false;
	}
	errno = E2BIG;
	return true;
}

// Capture the actual call's exception flags before preparing the independent reference state.
static inline int parse_flags(void) { return fetestexcept(FE_ALL_EXCEPT); }

// Capture the actual call's rounding mode before the reference resets it.
static inline int parse_round(void) { return fegetround(); }

// Print the complete native representation without converting or numerically comparing NaNs.
static inline void parse_dump(const void *value, size_t size)
{
#if defined(WOVE_TEST_NATIVE_PARSE_F64X) || defined(WOVE_TEST_NATIVE_PARSE_F128)
	if (size == sizeof(fixture_parse_wide)) { FIXTURE_PARSE_WIDE_DUMP(value); return; }
#endif
	const unsigned char *bytes = value;
	// Preserve every native result byte in failure diagnostics.
	for (size_t i = 0; i < size; i++) {
		fprintf(stderr, "%02x", bytes[i]);
	}
}

// Compare observed status and native result bytes, with diagnostics that retain the actual values.
static inline bool parse_equal(const void *actual, const void *expected, size_t size,
	int actual_errno, int expected_errno, int flags, int expected_flags, int rounding, int expected_rounding)
{
	bool equal = parse_same_wide(actual, expected, size) && actual_errno == expected_errno
		&& flags == expected_flags && rounding == expected_rounding;
	// A mismatch reports native bytes and status instead of relying on floating-point formatting.
	if (!equal) {
		fprintf(stderr, "native parse actual="); parse_dump(actual, size);
		fprintf(stderr, " expected="); parse_dump(expected, size);
		fprintf(stderr, " errno=%d/%d flags=%x/%x round=%x/%x\n",
			actual_errno, expected_errno, flags, expected_flags, rounding, expected_rounding);
	}
	return equal;
}

// Compare a real strtof32 no-end call with the original Float32 result and immediately captured status.
static inline bool parse_observe32(fixture_parse_context *context, int index, const char *text,
	_Float32 actual, int actual_errno, int flags, int rounding)
{
	// Check complete input transport and require each tuple exactly once.
	if (index < 0 || index >= fixture_parse_count || strcmp(text, fixture_parse_cases[index]) != 0
		|| context->seen[0][context->mode][context->seeded][index]
		|| !parse_prepare(context, context->mode, context->seeded)) {
		return false;
	}
	_Float32 expected = fixture_parse32_native(text, NULL);
	int expected_errno = errno;
	int expected_flags = fetestexcept(FE_ALL_EXCEPT);
	int expected_rounding = fegetround();
	context->seen[0][context->mode][context->seeded][index] = true;
	return parse_equal(&actual, &expected, sizeof(actual), actual_errno, expected_errno,
		flags, expected_flags, rounding, expected_rounding);
}

// Compare the selected wide native parser's no-end call with its exact result and immediately captured status.
static inline bool parse_observe64(fixture_parse_context *context, int index, const char *text,
	fixture_parse_wide actual, int actual_errno, int flags, int rounding)
{
	// Check complete input transport and require each tuple exactly once.
	if (index < 0 || index >= fixture_parse_count || strcmp(text, fixture_parse_cases[index]) != 0
		|| context->seen[1][context->mode][context->seeded][index]
		|| !parse_prepare(context, context->mode, context->seeded)) {
		return false;
	}
	fixture_parse_wide expected = fixture_parse64_native(text, NULL);
	int expected_errno = errno;
	int expected_flags = fetestexcept(FE_ALL_EXCEPT);
	int expected_rounding = fegetround();
	context->seen[1][context->mode][context->seeded][index] = true;
	return parse_equal(&actual, &expected, sizeof(actual), actual_errno, expected_errno,
		flags, expected_flags, rounding, expected_rounding);
}

// Observe ordinary Wove forwarding of parsed Float32 values into both canonical neighbor operations.
static inline bool parse_forward32(const char *text, _Float32 upper, _Float32 lower)
{
	_Float32 value = fixture_parse32_native(text, NULL);
	_Float32 expected_up = nextupf32(value), expected_down = nextdownf32(value);
	return parse_same_wide(&upper, &expected_up, sizeof(upper))
		&& parse_same_wide(&lower, &expected_down, sizeof(lower));
}

// Observe ordinary Wove forwarding of the selected wide native value into its own two neighbor operations.
static inline bool parse_forward64(const char *text, fixture_parse_wide upper, fixture_parse_wide lower)
{
	fixture_parse_wide value = fixture_parse64_native(text, NULL);
	fixture_parse_wide expected_up = FIXTURE_PARSE_UP(value), expected_down = FIXTURE_PARSE_DOWN(value);
	return parse_same_wide(&upper, &expected_up, sizeof(upper))
		&& parse_same_wide(&lower, &expected_down, sizeof(lower));
}

// Require every width/mode/seed/input tuple for normal execution or precisely the first pair for early exit.
static inline bool parse_complete(const fixture_parse_context *context, bool early)
{
	// Exhaustively check visited tuples, including absence of work after an early return.
	for (int width = 0; width < 2; width++) {
		for (int mode = 0; mode < 4; mode++) {
			for (int seeded = 0; seeded < 2; seeded++) {
				for (int index = 0; index < fixture_parse_count; index++) {
					bool expected = width >= fixture_parse_first_width && (!early || (mode == 0 && seeded == 0 && index == 0));
					if (context->seen[width][mode][seeded][index] != expected) { return false; }
				}
			}
		}
	}
	return true;
}

// Confirm partial setup and normal or early owner destruction each restored all captured caller state.
static inline bool parse_clean(int drops)
{
	return fixture_parse_live == 0 && fixture_parse_drops == drops && fixture_parse_restores == drops;
}
#endif

#if defined(__linux__) && defined(WOVE_TEST_STDLIB_FORMAT)
#include "format.h"
#endif
