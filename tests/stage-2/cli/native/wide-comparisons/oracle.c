/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "oracle.h"
#include <errno.h>
#include <stdint.h>

static wchar_t expected_left[9];
static wchar_t expected_right[9];
static const wchar_t *original_left;
static const wchar_t *original_right;
static size_t original_left_width;
static size_t original_right_width;
static int expected_result;
static int expected_errno;

/* Supply a genuine independent native locale; canonical Wove ownership calls freelocale. */
locale_t comparison_locale(void) {
    return newlocale(LC_CTYPE_MASK | LC_COLLATE_MASK, "C", (locale_t)0);
}

/* Snapshot complete fixture inputs and compare an independent native call in the same locale. */
bool comparison_prepare(const wchar_t *left, size_t left_width,
                        const wchar_t *right, size_t right_width,
                        size_t count, locale_t locale) {
    /* Only the fixture snapshots are bounded; count keeps its complete native domain. */
    if (!left || !right || left_width > 8 || right_width > 8 || !locale) {
        return false;
    }
    original_left = left;
    original_right = right;
    original_left_width = left_width;
    original_right_width = right_width;
    wmemcpy(expected_left, left, left_width);
    wmemcpy(expected_right, right, right_width);
    expected_left[left_width] = L'\0';
    expected_right[right_width] = L'\0';
    errno = EDOM;
#if defined(FIXTURE_COUNTED)
    expected_result = wcsncasecmp_l(expected_left, expected_right, count, locale);
#elif defined(FIXTURE_COLLATE)
    (void)count;
    expected_result = wcscoll_l(expected_left, expected_right, locale);
#else
    (void)count;
    expected_result = wcscasecmp_l(expected_left, expected_right, locale);
#endif
    expected_errno = errno;
    errno = EDOM;
    return true;
}

/* Preserve exact native signed values, errno, original pointer identities and every source element. */
bool comparison_observe(const wchar_t *left, size_t left_width,
                        const wchar_t *right, size_t right_width,
                        int result, int error) {
    return left == original_left && right == original_right
        && left_width == original_left_width && right_width == original_right_width
        && result == expected_result && error == expected_errno
        && wmemcmp(left, expected_left, left_width) == 0
        && wmemcmp(right, expected_right, right_width) == 0;
}

/* Obtain the actual target-native maximum without assuming size_t's width. */
size_t comparison_max(void) {
    return SIZE_MAX;
}
