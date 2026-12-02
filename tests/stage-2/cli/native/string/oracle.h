// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <locale.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

// Only the GNU comparison clients activate their independent corpus and private locale ownership.
#ifdef WOVE_TEST_STRVERSCMP
#include "version.h"
#endif

_Static_assert(_Generic(&strlen, size_t (*)(const char *): 1, default: 0), "native strlen prototype");
_Static_assert(_Generic(&strcmp, int (*)(const char *, const char *): 1, default: 0), "native strcmp prototype");
_Static_assert(_Generic(&strncmp, int (*)(const char *, const char *, size_t): 1, default: 0), "native strncmp prototype");
_Static_assert(_Generic(&strcoll, int (*)(const char *, const char *): 1, default: 0), "native strcoll prototype");
_Static_assert(_Generic(&strerror, char *(*)(int): 1, default: 0), "native strerror prototype");
_Static_assert(_Generic(&memcmp, int (*)(const void *, const void *, size_t): 1, default: 0), "native memcmp prototype");
// Only the optional bounded fixture requests this non-ISO declaration's prototype.
#ifdef WOVE_TEST_STRNLEN
_Static_assert(_Generic(&strnlen, size_t (*)(const char *, size_t): 1, default: 0), "native strnlen prototype");
#endif

static char saved[512];

// Compute comparison controls independently, retaining unsigned-byte and prefix semantics.
static inline int32_t fixture_binary_expected(int32_t which)
{
	const unsigned char left[] = {0, 128, 255, 7};
	const unsigned char right[] = {0, 128, 254, 9};
	const unsigned char high[] = {128};
	const unsigned char low[] = {127};
	// Nonzero comparison magnitudes may differ when the native compiler folds a call.
	switch (which) {
	case 0: return memcmp(left, left, sizeof(left));
	case 1: return memcmp(left, right, 2);
	case 2: return memcmp(left, right, sizeof(left));
	case 3: return memcmp(right, left, sizeof(left));
	case 4: return memcmp(high, low, sizeof(high));
	case 5: return memcmp(low, high, sizeof(low));
	default: return memcmp(left, right, 0);
	}
}

// Use the header's real size_t and independent strlen result for each bounded expectation.
static inline size_t fixture_bounded_expected(size_t maximum)
{
	const size_t length = strlen("abc");
	return length < maximum ? length : maximum;
}

// Supply the actual native maximum without choosing a Wove scalar width.
static inline size_t fixture_maximum_count(void)
{
	return SIZE_MAX;
}

// Fix the fixture's collation locale before comparing ordering signs.
static inline bool fixture_c_collation(void)
{
	return setlocale(LC_COLLATE, "C") != NULL;
}

// Save an independent copy of the native message before the Wove snapshots.
static inline bool fixture_save_error(int32_t error)
{
	const char *message = strerror(error);
	// Bound the copy by the fixture's storage capacity.
	if (message == NULL || strlen(message) >= sizeof(saved)) {
		return false;
	}
	memcpy(saved, message, strlen(message) + 1);
	return true;
}

// Compare the retained snapshot with the value saved before the later call.
static inline bool fixture_matches_saved(const char *text)
{
	return strcmp(text, saved) == 0;
}

// Compare the second snapshot with the native message for its own error.
static inline bool fixture_matches_error(const char *text, int32_t error)
{
	const char *message = strerror(error);
	return message != NULL && strcmp(text, message) == 0;
}

#ifdef WOVE_TEST_TRANSFORM
_Static_assert(_Generic(&strxfrm, size_t (*)(char *, const char *, size_t): 1, default: 0), "native strxfrm prototype");

// Select independent native inputs without inspecting the Wove source view.
static inline const char *fixture_xfrm_input(int32_t kind)
{
	return kind == 0 ? "" : kind == 1 ? "abc" : "abd";
}

// Preserve the native required length even when the local destination is truncated.
static inline size_t fixture_xfrm_required(int32_t kind, size_t capacity)
{
	char output[5];
	return strxfrm(output, fixture_xfrm_input(kind), capacity);
}

// Read only a complete native reference key, including its terminating NUL.
static inline unsigned char fixture_xfrm_byte(int32_t kind, int32_t index)
{
	char output[5];
	(void)strxfrm(output, fixture_xfrm_input(kind), sizeof output);
	return (unsigned char)output[index];
}

// Exercise the real native count width before any destination access.
static inline size_t fixture_xfrm_maximum(void)
{
	return SIZE_MAX;
}

#endif

#ifdef WOVE_TEST_SPAN
#include <stdlib.h>
_Static_assert(_Generic(&strspn, size_t (*)(const char *, const char *): 1, default: 0), "native strspn prototype");
_Static_assert(_Generic(&strcspn, size_t (*)(const char *, const char *): 1, default: 0), "native strcspn prototype");

// Query independent native inputs, preserving byte counts at the actual size_t width.
static inline size_t fixture_span_count(int32_t kind, int32_t complement)
{
	static const char *const texts[] = {"","","abc","abcabX","abcabX","abc","abc","abc","abc","abc","abc","\xc3\xa9x","\xc3\xa9x","\xc3\xa9x","\xc3\xa9x","abccba","abccba"};
	static const char *const sets[] = {"","abc","","abc","X","bc","a","cab","bbccaabb","xyz","abc","\xc3\xa9","\xc3\x83","\xc2\xa9","x","ab","c"};
	// Keep the fixture's table access within its authored finite case list.
	if (kind < 0 || (size_t)kind >= sizeof texts / sizeof texts[0]) {
		abort();
	}
	return complement == 0 ? strspn(texts[kind], sets[kind]) : strcspn(texts[kind], sets[kind]);
}
#endif
