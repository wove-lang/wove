// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_WIDE_INTEGER_LOCALE_ORACLE_H
#define WOVE_WIDE_INTEGER_LOCALE_ORACLE_H
#include "user.h"
#include "wide-integer-reference.h"

// Own a real locale for both character classification and numeric conversion.
static inline void *fixture_locale(const char *name) {
    return newlocale(LC_CTYPE_MASK | LC_NUMERIC_MASK, name, (locale_t)0);
}

// Compare wcstol_l with a direct call in the same live locale on independent terminated storage.
static inline bool fixture_long_l(uint32_t test, int32_t base, long value,
    wchar_t *actual_end, const wchar_t *source, size_t count, int32_t error, bool omitted, locale_t locale) {
    wchar_t reference[128];
    uint32_t length = fixture_input(0, test, reference, 128);
    // Both native calls receive genuine original terminated wide strings.
    if (length == UINT32_MAX || count != (size_t)length + 1) {
        return false;
    }
    wchar_t *end = NULL;
    errno = EDOM;
    long expected = wcstol_l(reference, omitted ? NULL : &end, base, locale);
    int expected_error = errno;
    return value == expected && error == expected_error &&
        (omitted ? actual_end == NULL : actual_end == source + (end - reference)) &&
        memcmp(source, reference, count * sizeof *source) == 0;
}

// Compare wcstoll_l with a direct call in the same live locale on independent terminated storage.
static inline bool fixture_long_long_l(uint32_t test, int32_t base, long long value,
    wchar_t *actual_end, const wchar_t *source, size_t count, int32_t error, bool omitted, locale_t locale) {
    wchar_t reference[128];
    uint32_t length = fixture_input(1, test, reference, 128);
    // Both native calls receive genuine original terminated wide strings.
    if (length == UINT32_MAX || count != (size_t)length + 1) {
        return false;
    }
    wchar_t *end = NULL;
    errno = EDOM;
    long long expected = wcstoll_l(reference, omitted ? NULL : &end, base, locale);
    int expected_error = errno;
    return value == expected && error == expected_error &&
        (omitted ? actual_end == NULL : actual_end == source + (end - reference)) &&
        memcmp(source, reference, count * sizeof *source) == 0;
}

// Compare wcstoul_l with a direct call in the same live locale on independent terminated storage.
static inline bool fixture_ulong_l(uint32_t test, int32_t base, unsigned long value,
    wchar_t *actual_end, const wchar_t *source, size_t count, int32_t error, bool omitted, locale_t locale) {
    wchar_t reference[128];
    uint32_t length = fixture_input(2, test, reference, 128);
    // Both native calls receive genuine original terminated wide strings.
    if (length == UINT32_MAX || count != (size_t)length + 1) {
        return false;
    }
    wchar_t *end = NULL;
    errno = EDOM;
    unsigned long expected = wcstoul_l(reference, omitted ? NULL : &end, base, locale);
    int expected_error = errno;
    return value == expected && error == expected_error &&
        (omitted ? actual_end == NULL : actual_end == source + (end - reference)) &&
        memcmp(source, reference, count * sizeof *source) == 0;
}

// Compare wcstoull_l with a direct call in the same live locale on independent terminated storage.
static inline bool fixture_ulong_long_l(uint32_t test, int32_t base, unsigned long long value,
    wchar_t *actual_end, const wchar_t *source, size_t count, int32_t error, bool omitted, locale_t locale) {
    wchar_t reference[128];
    uint32_t length = fixture_input(3, test, reference, 128);
    // Both native calls receive genuine original terminated wide strings.
    if (length == UINT32_MAX || count != (size_t)length + 1) {
        return false;
    }
    wchar_t *end = NULL;
    errno = EDOM;
    unsigned long long expected = wcstoull_l(reference, omitted ? NULL : &end, base, locale);
    int expected_error = errno;
    return value == expected && error == expected_error &&
        (omitted ? actual_end == NULL : actual_end == source + (end - reference)) &&
        memcmp(source, reference, count * sizeof *source) == 0;
}

#endif
