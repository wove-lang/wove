// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_TEST_WCHAR_SEARCH_H
#define WOVE_TEST_WCHAR_SEARCH_H
#include <wchar.h>
#include <stdint.h>
#include <stdbool.h>
#include <errno.h>

// Establish the same native errno before the Wove-facing and independent native calls.
static inline void fixture_prepare(void) { errno = EDOM; }

// Compare the actual pointer, absence and errno against a fresh native search of the same view.
static inline bool fixture_search(const wchar_t *text, const wchar_t *needle, wchar_t character, int32_t operation, wchar_t *observed, bool present) {
	const int actual_errno = errno;
	errno = EDOM;
	const wchar_t *result = NULL;
	// Native declarations and their actual return values remain Clang's authority.
	switch (operation) {
		case 0: result = wcschr(text, character); break;
		case 1: result = wcsrchr(text, character); break;
		case 2: result = wcspbrk(text, needle); break;
		case 3: result = wcsstr(text, needle); break;
		default: return false;
	}
	return actual_errno == errno && observed == result && present == (result != NULL);
}
#endif
