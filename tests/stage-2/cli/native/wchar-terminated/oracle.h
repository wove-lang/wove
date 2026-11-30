// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_TERMINATED_WIDE_ORACLE_H
#define WOVE_TERMINATED_WIDE_ORACLE_H
#include <stdbool.h>
#include <stddef.h>
#include <locale.h>
#include <wchar.h>

_Static_assert(_Generic(&wcslen, size_t (*)(const wchar_t *): 1, default: 0), "wcslen prototype");
_Static_assert(_Generic(&wcscmp, int (*)(const wchar_t *, const wchar_t *): 1, default: 0), "wcscmp prototype");
_Static_assert(_Generic(&wcscoll, int (*)(const wchar_t *, const wchar_t *): 1, default: 0), "wcscoll prototype");
_Static_assert(_Generic(&wcsspn, size_t (*)(const wchar_t *, const wchar_t *): 1, default: 0), "wcsspn prototype");
_Static_assert(_Generic(&wcscspn, size_t (*)(const wchar_t *, const wchar_t *): 1, default: 0), "wcscspn prototype");

// Give the independent native oracle a bounded stack string built from original view elements.
static inline bool fixture_copy(wchar_t output[64], const wchar_t *input, size_t count) {
	if (count >= 64) return false;
	for (size_t index = 0; index < count; ++index) output[index] = input[index];
	output[count] = 0;
	return true;
}

// Compare each scalar result with its real libc operation on separately terminated stack storage.
static inline bool fixture_results(const wchar_t *left, size_t left_count, const wchar_t *right,
		size_t right_count, size_t length, int comparison, int collation, size_t accept, size_t reject) {
	wchar_t a[64], b[64];
	if (!fixture_copy(a, left, left_count) || !fixture_copy(b, right, right_count)) return false;
	// C guarantees comparison sign; separate storage need not produce the same nonzero magnitude.
	const int expected_comparison = (wcscmp)(a, b);
	const int expected_collation = (wcscoll)(a, b);
	return length == (wcslen)(a)
		&& (comparison > 0) == (expected_comparison > 0) && (comparison < 0) == (expected_comparison < 0)
		&& (collation > 0) == (expected_collation > 0) && (collation < 0) == (expected_collation < 0)
		&& accept == (wcsspn)(a, b) && reject == (wcscspn)(a, b);
}

// Always exercise C collation and additionally exercise a UTF-8 locale when installed.
static inline bool fixture_locale(int selected) {
	if (!selected) return setlocale(LC_ALL, "C") != NULL;
	if (setlocale(LC_ALL, "en_US.UTF-8") != NULL) return true;
	return setlocale(LC_ALL, "C.UTF-8") != NULL;
}
#endif
