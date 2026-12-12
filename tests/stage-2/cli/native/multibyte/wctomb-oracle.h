// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_WCTOMB_ORACLE_H
#define WOVE_WCTOMB_ORACLE_H
#include "oracle.h"
#include <limits.h>

static const char *fixture_wctomb_watched;
static size_t fixture_wctomb_visible;

// Supply an actual native wide character that requires multiple UTF-8 bytes.
static inline wchar_t fixture_wctomb_multibyte(void) { return L'\u00e9'; }
// Supply an unrepresentable surrogate in both tested C and named UTF-8 locales.
static inline wchar_t fixture_wctomb_invalid(void) { return (wchar_t)0xd800; }
// Read the actual current native bound for caller allocation and guard validation.
static inline size_t fixture_wctomb_capacity(void) { return (size_t)MB_CUR_MAX; }

// Compare an independent direct conversion and inspect initialized output only where its result defines it.
static inline bool fixture_wctomb_matches(wchar_t input, const char *actual, size_t visible,
        size_t capacity, bool absent, int32_t observed, int32_t observed_errno) {
    char expected[MB_LEN_MAX + 3];
    // The test allocation and original view must reflect the current native locale bound.
    if (visible != capacity + 3 || capacity != (size_t)MB_CUR_MAX || capacity > MB_LEN_MAX) { return false; }
    memset(expected, 85, sizeof expected);
    (void)wctomb(NULL, 0);
    errno = EDOM;
    int result = wctomb(absent ? NULL : expected + 1, input);
    int result_errno = errno;
    if (result != observed || result_errno != observed_errno) { return false; }
    // A failed conversion defines no readable output prefix; guards and untouched query storage remain observable.
    for (size_t i = 0; i < visible; ++i) {
        bool guard = absent || i == 0 || i >= 1 + capacity;
        if (guard && actual[i] != 85) { return false; }
        if (!absent && result >= 0 && actual[i] != expected[i]) { return false; }
    }
    return true;
}

// A rejected short view must not let native output touch any caller byte.
static void fixture_wctomb_exit_observer(void) {
    // The watched allocation stays live because this process is deliberately exiting at the call precondition.
    for (size_t i = 0; i < fixture_wctomb_visible; ++i) {
        if (fixture_wctomb_watched[i] != 85) { _Exit(95); }
    }
}
// Initialize and watch only fixture-owned caller storage for the expected fatal boundary.
static inline bool fixture_wctomb_watch(char *data, size_t visible) {
    memset(data, 85, visible);
    fixture_wctomb_watched = data;
    fixture_wctomb_visible = visible;
    return atexit(fixture_wctomb_exit_observer) == 0;
}
// Fatal controls own their process locale and cannot silently omit the UTF-8 capacity boundary.
static inline bool fixture_wctomb_fatal_locale(bool utf8) {
    // Select a real named UTF-8 locale when the failure control requests its larger runtime bound.
    if (utf8) { return setlocale(LC_CTYPE, "en_US.UTF-8") != NULL || setlocale(LC_CTYPE, "C.UTF-8") != NULL; }
    return setlocale(LC_CTYPE, "C") != NULL;
}
#endif
