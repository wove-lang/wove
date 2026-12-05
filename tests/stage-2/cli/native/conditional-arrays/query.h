// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef CONDITIONAL_ARRAY_QUERY_H
#define CONDITIONAL_ARRAY_QUERY_H
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <wchar.h>

// Construct a native count without assuming its representation in Wove.
static inline size_t query_size(uint32_t value) { return value; }
// Bound test allocation only; the native result itself stays a size_t.
static inline uint32_t query_length(size_t value) { return value > 0 && value <= 4096 ? (uint32_t)value : 0; }
// Select the native path configuration constant through the header.
static inline int32_t query_path(void) { return _CS_PATH; }
// Supply a canonical native char suffix guard.
static inline char query_char(void) { return 'Z'; }
// Observe a suffix without converting native char signedness.
static inline bool query_char_unchanged(char value) { return value == 'Z'; }
// Give the direct and independent native calls the same incoming errno.
static inline void query_prepare_errno(void) { errno = EDOM; }
// Capture the direct result's errno before another operation can replace it.
static inline int32_t query_errno(void) { return errno; }
// Compare the native result, errno and defined output prefix at a positive capacity.
static inline bool query_path_matches(const char *data, size_t count, size_t result, int32_t observed_errno) {
	char expected[4096];
	if (count == 0 || count > sizeof(expected)) { return false; }
	int saved = errno;
	errno = EDOM;
	size_t wanted = confstr(_CS_PATH, expected, count);
	int wanted_errno = errno;
	errno = saved;
	return wanted > 0 && result == wanted && observed_errno == wanted_errno
		&& memcmp(data, expected, wanted < count ? wanted : count) == 0;
}
// Build a small terminated input using actual native wide character values.
static inline wchar_t query_wide(uint32_t index) {
	static const wchar_t input[] = L"ab";
	return index < 3 ? input[index] : L'Z';
}
// Observe present zero-capacity and suffix storage independently of pointer bits.
static inline bool query_wide_unchanged(wchar_t value) { return value == L'Z'; }
// Compare only native-defined bytes; zero capacity performs no output read.
static inline bool query_wide_matches(const wchar_t *data, size_t count, size_t result, int32_t observed_errno) {
	wchar_t expected[8];
	if (count > 8) { return false; }
	int saved = errno;
	errno = EDOM;
	size_t wanted = wcsxfrm(expected, L"ab", count);
	int wanted_errno = errno;
	errno = saved;
	return result == wanted && observed_errno == wanted_errno
		&& (count == 0 || (wanted < count && wmemcmp(data, expected, wanted + 1) == 0));
}
#endif
