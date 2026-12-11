// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_TEST_STRING_SEARCH_H
#define WOVE_TEST_STRING_SEARCH_H
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <errno.h>

// Establish the same native errno before the Wove-facing and independent native calls.
static inline void fixture_prepare(void) { errno = EDOM; }

// Compare the original pointer, native absence, normalized element position and errno against the same real API.
static inline bool fixture_search(const char *text, const char *needle, int32_t character, int32_t operation, char *observed, bool present, uint32_t position) {
	const int actual_errno = errno;
	errno = EDOM;
	const char *result = NULL;
	// Native declarations and their actual return values remain Clang's authority.
	switch (operation) {
		case 0: result = strchr(text, character); break;
		case 1: result = strrchr(text, character); break;
		case 2: result = strpbrk(text, needle); break;
		case 3: result = strstr(text, needle); break;
#ifdef WOVE_TEST_STRCASESTR
		case 4: result = strcasestr(text, needle); break;
#endif
#ifdef WOVE_TEST_STRCHRNUL
		case 5: result = strchrnul(text, character); break;
#endif
		default: return false;
	}
	return actual_errno == errno && observed == result && present == (result != NULL) &&
		(!present || position == (uint32_t)(result - text));
}
#endif
