// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_WIDE_FLOAT_LOCALE_ORACLE_H
#define WOVE_WIDE_FLOAT_LOCALE_ORACLE_H
#include "narrow-float-reference.h"

// Reuse native precision/range witnesses as original whole WChar elements, preserving all terminators and canaries.
static inline uint32_t fixture_wide_input(uint32_t kind, uint32_t test, wchar_t *output, size_t count) {
    uint8_t bytes[128];
    uint32_t length = fixture_input(kind, test, bytes, 128);
    // Every numeric witness consists of ASCII bytes and fits together with its original wide terminator and following data.
    if (length == UINT32_MAX || (size_t)length + 3 > count) {
        return UINT32_MAX;
    }
    // Construct original native elements; no pointer into this temporary byte storage escapes.
    for (uint32_t index = 0; index < length + 3; index++) {
        output[index] = (wchar_t)bytes[index];
    }
    return length;
}

// Compare wcstof_l directly in the same live locale on independent original terminated wide storage.
static inline bool fixture_wide_float(uint32_t test, float value, wchar_t *actual_end,
    const wchar_t *source, size_t count, int32_t error, bool omitted, locale_t locale) {
    wchar_t reference[128];
    uint32_t length = fixture_wide_input(0, test, reference, 128);
    // No native parser receives an invalid or unterminated fixture-owned source.
    if (length == UINT32_MAX || (size_t)length + 3 != count) {
        return false;
    }
    wchar_t *end = NULL;
    errno = EDOM;
    float expected = wcstof_l(reference, omitted ? NULL : &end, locale);
    int expected_errno = errno;
    bool same = (isnan(value) && isnan(expected)) || value == expected;
    return same && !!signbit(value) == !!signbit(expected) && error == expected_errno
        && (omitted ? actual_end == NULL : actual_end == source + (end - reference))
        && memcmp(source, reference, count * sizeof *source) == 0;
}

// Compare wcstod_l directly in the same live locale on independent original terminated wide storage.
static inline bool fixture_wide_double(uint32_t test, double value, wchar_t *actual_end,
    const wchar_t *source, size_t count, int32_t error, bool omitted, locale_t locale) {
    wchar_t reference[128];
    uint32_t length = fixture_wide_input(1, test, reference, 128);
    // No native parser receives an invalid or unterminated fixture-owned source.
    if (length == UINT32_MAX || (size_t)length + 3 != count) {
        return false;
    }
    wchar_t *end = NULL;
    errno = EDOM;
    double expected = wcstod_l(reference, omitted ? NULL : &end, locale);
    int expected_errno = errno;
    bool same = (isnan(value) && isnan(expected)) || value == expected;
    return same && !!signbit(value) == !!signbit(expected) && error == expected_errno
        && (omitted ? actual_end == NULL : actual_end == source + (end - reference))
        && memcmp(source, reference, count * sizeof *source) == 0;
}

// Compare wcstold_l directly in the same live locale on independent original terminated wide storage.
static inline bool fixture_wide_long_double(uint32_t test, long double value, wchar_t *actual_end,
    const wchar_t *source, size_t count, int32_t error, bool omitted, locale_t locale) {
    wchar_t reference[128];
    uint32_t length = fixture_wide_input(2, test, reference, 128);
    // No native parser receives an invalid or unterminated fixture-owned source.
    if (length == UINT32_MAX || (size_t)length + 3 != count) {
        return false;
    }
    wchar_t *end = NULL;
    errno = EDOM;
    long double expected = wcstold_l(reference, omitted ? NULL : &end, locale);
    int expected_errno = errno;
    bool same = (isnan(value) && isnan(expected)) || value == expected;
    return same && !!signbit(value) == !!signbit(expected) && error == expected_errno
        && (omitted ? actual_end == NULL : actual_end == source + (end - reference))
        && memcmp(source, reference, count * sizeof *source) == 0;
}

// Compare captured native pointer bits after parsing a separate null-output input.
static inline bool fixture_wide_same(wchar_t *left, wchar_t *right) {
    return left == right;
}

// Observe the original complete-input end after the real locale owner has been destroyed.
static inline bool fixture_wide_after_locale(wchar_t *end, const wchar_t *source, size_t count) {
    return count > 5 && end == source + 5 && *end == 0;
}

#endif
