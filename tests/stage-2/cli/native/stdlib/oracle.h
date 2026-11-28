// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <errno.h>
#include <locale.h>
#include <math.h>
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

// Query and reset the native conversion state using the header's NULL.
static inline int fixture_mblen_reset(void)
{
	return mblen(NULL, 0);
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
	long double without_end, int32_t position, int32_t with_errno, int32_t without_errno)
{
	char *end = NULL;
	errno = 0;
	long double expected = strtold(text, &end);
	int expected_errno = errno;
	errno = 0;
	long double expected_without = strtold(text, NULL);
	return position == end - text && with_errno == expected_errno && without_errno == errno
		&& with_end == expected && !!signbit(with_end) == !!signbit(expected)
		&& without_end == expected_without && !!signbit(without_end) == !!signbit(expected_without);
}

_Static_assert(_Generic(&strtof, float (*)(const char *, char **): 1, default: 0),
	"native strtof prototype");

// Compare both float bridge forms with independent native conversions.
static inline bool fixture_strtof_matches(const char *text, float with_end,
	float without_end, int32_t position, int32_t with_errno, int32_t without_errno)
{
	char *end = NULL;
	errno = 0;
	float expected = strtof(text, &end);
	int expected_errno = errno;
	errno = 0;
	float expected_without = strtof(text, NULL);
	return position == end - text && with_errno == expected_errno && without_errno == errno
		&& with_end == expected && !!signbit(with_end) == !!signbit(expected)
		&& without_end == expected_without && !!signbit(without_end) == !!signbit(expected_without);
}

_Static_assert(_Generic(&strtod, double (*)(const char *, char **): 1, default: 0),
	"native strtod prototype");

// Compare both double bridge forms with independent native conversions.
static inline bool fixture_strtod_matches(const char *text, double with_end,
	double without_end, int32_t position, int32_t with_errno, int32_t without_errno)
{
	char *end = NULL;
	errno = 0;
	double expected = strtod(text, &end);
	int expected_errno = errno;
	errno = 0;
	double expected_without = strtod(text, NULL);
	return position == end - text && with_errno == expected_errno && without_errno == errno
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
	int64_t without_end, int32_t position, int32_t with_errno, int32_t without_errno,
	int32_t expected_position, int32_t required_errno, bool long_long)
{
	char *end = NULL;
	errno = 0;
	int64_t expected = long_long ? strtoll(text, &end, base) : strtol(text, &end, base);
	int expected_errno = errno;
	errno = 0;
	int64_t expected_without = long_long ? strtoll(text, NULL, base) : strtol(text, NULL, base);
	// Negative expectations leave the position or errno to the active C header and library.
	return position == end - text && (expected_position < 0 || position == expected_position)
		&& with_errno == expected_errno && without_errno == errno
		&& (required_errno < 0 || (with_errno == required_errno && without_errno == required_errno))
		&& with_end == expected && without_end == expected_without;
}

// Compare both unsigned bridge forms after the exact native calls.
static inline bool fixture_unsigned_matches(const char *text, int32_t base, uint64_t with_end,
	uint64_t without_end, int32_t position, int32_t with_errno, int32_t without_errno,
	int32_t expected_position, int32_t required_errno, bool long_long)
{
	char *end = NULL;
	errno = 0;
	uint64_t expected = long_long ? strtoull(text, &end, base) : strtoul(text, &end, base);
	int expected_errno = errno;
	errno = 0;
	uint64_t expected_without = long_long ? strtoull(text, NULL, base) : strtoul(text, NULL, base);
	// Negative expectations leave the position or errno to the active C header and library.
	return position == end - text && (expected_position < 0 || position == expected_position)
		&& with_errno == expected_errno && without_errno == errno
		&& (required_errno < 0 || (with_errno == required_errno && without_errno == required_errno))
		&& with_end == expected && without_end == expected_without;
}
