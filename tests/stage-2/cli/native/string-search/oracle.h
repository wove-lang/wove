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

// Search a fresh prepared input and report native presence, element position and errno independently.
static inline bool fixture_search(const char *text, const char *needle, int32_t character, int32_t operation, uint32_t *offset, bool *errno_match) {
	const int actual_errno = errno;
	errno = EDOM;
	const char *result = NULL;
	// Native declarations and their actual return values remain Clang's authority.
	switch (operation) {
		case 0: result = strchr(text, character); break;
		case 1: result = strrchr(text, character); break;
		case 2: result = strpbrk(text, needle); break;
		case 3: result = strstr(text, needle); break;
		default: *errno_match = false; return false;
	}
	*errno_match = actual_errno == errno;
	// Absence leaves the caller's offset canary untouched.
	if (result == NULL) { return false; }
	*offset = (uint32_t)(result - text);
	return true;
}
#endif
