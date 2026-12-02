// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <errno.h>
#include <locale.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct version_pair { const char *left, *right; int sign; };
static const struct version_pair version_pairs[] = {
	{"", "", 0}, {"v2", "v10", -1}, {"v10", "v2", 1},
	{"no digit", "no digit", 0}, {"alpha1", "alpha001", 1},
	{"part1_f012", "part1_f01", 1}, {"foo.009", "foo.0", -1},
	{"v999999999999999999999999999999", "v1000000000000000000000000000000", -1},
	{"alphaA", "alphaZ", -1}, {"v000", "v00", -1}, {"v01", "v010", -1},
	{"v09", "v0", -1}, {"v0", "v1", -1}, {"v9", "v10", -1},
	{"x", "x1", -1}, {"file12x", "file12y", -1}
};
static int (*volatile version_reference)(const char *, const char *) = strverscmp;
typedef struct fixture_version_context {
	locale_t locale, previous;
	int saved_errno;
	bool active;
	unsigned char seen[16][2][2];
	uint32_t observations;
} fixture_version_context;
static uint32_t version_drops;
static locale_t version_baseline;
static bool version_baseline_captured, version_bad;

// Restore the borrowed previous locale before freeing the privately owned locale and context.
static inline void fixture_version_drop(fixture_version_context *context)
{
	if (context == NULL) { return; }
	int saved_errno = context->saved_errno;
	// An installed private locale must never be freed while it is still the calling thread's locale.
	if (context->active) {
		if (uselocale(context->previous) == (locale_t)0) { abort(); }
	}
	if (context->locale != (locale_t)0) { freelocale(context->locale); }
	++version_drops;
	free(context);
	errno = saved_errno;
}

// Own a private classification locale and exercise failures on both sides of locale activation.
static inline fixture_version_context *fixture_version_new(uint32_t unicode, uint32_t fail)
{
	int saved_errno = errno;
	fixture_version_context *context = calloc(1, sizeof(*context));
	if (context == NULL) { return NULL; }
	context->saved_errno = saved_errno;
	context->previous = uselocale((locale_t)0);
	// All six contexts must restore the same borrowed caller locale, even after partial setup.
	if (!version_baseline_captured) {
		version_baseline = context->previous;
		version_baseline_captured = true;
	}
	context->locale = newlocale(LC_CTYPE_MASK, unicode == 0 ? "C" : "C.UTF-8", (locale_t)0);
	// Unexpected native setup failure is distinct from an intentionally requested partial failure.
	if (context->previous == (locale_t)0 || context->locale == (locale_t)0) {
		version_bad = true;
		fixture_version_drop(context);
		return NULL;
	}
	// The first forced failure owns a locale that has not been installed.
	if (fail == 1u) {
		fixture_version_drop(context);
		return NULL;
	}
	// Preserve activation failure as a fixture failure while still releasing the initialized prefix.
	if (uselocale(context->locale) == (locale_t)0) {
		version_bad = true;
		fixture_version_drop(context);
		return NULL;
	}
	context->active = true;
	// The second forced failure must restore the previous thread locale before freeing the active one.
	if (fail == 2u) {
		fixture_version_drop(context);
		return NULL;
	}
	errno = saved_errno;
	return context;
}

// Return the independent corpus size without exposing any native array storage to Wove.
static inline uint32_t fixture_version_count(void)
{
	return (uint32_t)(sizeof(version_pairs) / sizeof(version_pairs[0]));
}

// Snapshot callers select their own left input, including a reversed corpus direction.
static inline const char *fixture_version_left(uint32_t index, uint32_t direction)
{
	if (index >= fixture_version_count() || direction > 1u) { return NULL; }
	return direction == 0 ? version_pairs[index].left : version_pairs[index].right;
}

// Select the independent right input before the Wove call, never from its returned result.
static inline const char *fixture_version_right(uint32_t index, uint32_t direction)
{
	if (index >= fixture_version_count() || direction > 1u) { return NULL; }
	return direction == 0 ? version_pairs[index].right : version_pairs[index].left;
}

// Reset native status only after input snapshots exist, keeping both C and Wove calls in the same locale.
static inline void fixture_version_prepare(fixture_version_context *context, uint32_t seed)
{
	if (!context->active || uselocale((locale_t)0) != context->locale) { abort(); }
	errno = seed == 0 ? EDOM : ERANGE;
}

// Compare complete input bytes, raw native results and status without implementing another version parser.
static inline bool fixture_version_observe(fixture_version_context *context,
	uint32_t index, uint32_t direction, uint32_t seed,
	const unsigned char *left, size_t left_length,
	const unsigned char *right, size_t right_length, int32_t actual, int32_t actual_errno)
{
	if (index >= fixture_version_count() || direction > 1u || seed > 1u) { return false; }
	const char *expected_left = fixture_version_left(index, direction);
	const char *expected_right = fixture_version_right(index, direction);
	size_t expected_left_length = strlen(expected_left), expected_right_length = strlen(expected_right);
	// Zero-length views need no dereference; every nonempty view must retain its complete original bytes.
	if (left_length != expected_left_length || right_length != expected_right_length ||
		(left_length != 0 && memcmp(left, expected_left, left_length) != 0) ||
		(right_length != 0 && memcmp(right, expected_right, right_length) != 0)) {
		return false;
	}
	if (context->seen[index][direction][seed] != 0) { return false; }
	int saved_errno = errno;
	errno = seed == 0 ? EDOM : ERANGE;
	int expected = version_reference(expected_left, expected_right);
	int expected_errno = errno;
	errno = saved_errno;
	int sign = direction == 0 ? version_pairs[index].sign : -version_pairs[index].sign;
	// Fixed semantic expectations and a separate volatile native call both constrain the observed transport.
	if (actual != expected || actual_errno != expected_errno || (actual > 0) - (actual < 0) != sign) {
		return false;
	}
	context->seen[index][direction][seed] = 1;
	++context->observations;
	return true;
}

// Complete runs cover every index/direction/status seed once; early runs cover the first actual call.
static inline bool fixture_version_complete(const fixture_version_context *context, bool early)
{
	return context->observations == (early ? 1u : fixture_version_count() * 4u) &&
		(!early || context->seen[0][0][0] == 1);
}

// Ownership cleanup must restore the original locale and run for every complete or partial context.
static inline bool fixture_version_clean(uint32_t drops)
{
	return !version_bad && version_baseline_captured && version_drops == drops &&
		uselocale((locale_t)0) == version_baseline;
}
