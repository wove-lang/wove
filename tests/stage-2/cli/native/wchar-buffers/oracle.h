// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_WCHAR_BUFFERS_ORACLE_H
#define WOVE_WCHAR_BUFFERS_ORACLE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <wchar.h>

_Static_assert(_Generic(&wmemcmp, int (*)(const wchar_t *, const wchar_t *, size_t): 1, default: 0),
	"wmemcmp uses element counts and const wchar_t pointers");
_Static_assert(_Generic(&wcsncmp, int (*)(const wchar_t *, const wchar_t *, size_t): 1, default: 0),
	"wcsncmp uses element counts and const wchar_t pointers");

// Even a zero-count native call requires valid addresses; Wove typed-array backing supplies them.
static inline bool fixture_backing(const wchar_t *left, const wchar_t *right, size_t count) {
	(void)count;
	return left != NULL && right != NULL;
}

// Check the exact libc integer result, including implementation-specific nonzero magnitudes.
static inline bool fixture_memcmp(const wchar_t *left, const wchar_t *right, size_t count, int result) {
	return result == (wmemcmp)(left, right, count);
}

// Preserve the native stop-at-NUL semantics rather than comparing raw storage.
static inline bool fixture_ncmp(const wchar_t *left, const wchar_t *right, size_t count, int result) {
	return result == (wcsncmp)(left, right, count);
}

// Return complete native wchar_t extrema without assuming its signedness in Wove.
static inline wchar_t fixture_extreme(int maximum) {
	return maximum ? WCHAR_MAX : WCHAR_MIN;
}

// Optional declarations are referenced only when their present-profile fixture expands the macro.
#define fixture_length(input, count, result) \
	((_Bool)(_Generic(&(wcsnlen), size_t (*)(const wchar_t *, size_t): 1, default: 0) \
		&& (result) == (wcsnlen)((input), (count))))

// Compare with the same libc locale policy and require the exact declared scalar prototype.
#define fixture_casecmp(left, right, count, result) \
	((_Bool)(_Generic(&(wcsncasecmp), int (*)(const wchar_t *, const wchar_t *, size_t): 1, default: 0) \
		&& (result) == (wcsncasecmp)((left), (right), (count))))
#endif
/* The display-width recipes share private locale ownership with the Darwin predicate recipes. */
#if defined(WOVE_TEST_WIDE_WIDTH)
#include "wide-query.h"
#endif
