// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <locale.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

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
