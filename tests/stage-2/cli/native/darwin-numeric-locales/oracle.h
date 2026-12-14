/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_DARWIN_NUMERIC_LOCALE_ORACLE_H
#define WOVE_DARWIN_NUMERIC_LOCALE_ORACLE_H
#include "user.h"
#include <stdbool.h>
#include <errno.h>
#include <math.h>
#ifdef __APPLE__
/* Acquire a real explicit character/numeric locale with canonical native cleanup. */
static inline locale_t extra_locale(const char *name) {
    return newlocale(LC_CTYPE_MASK | LC_NUMERIC_MASK, name, (locale_t)0);
}
/* Seed errno independently before each tested value-only conversion. */
static inline void extra_prepare(void) {
    errno = E2BIG;
}
/* Compare the complete native int result and native errno in the same live locale. */
static inline bool extra_int(const char *text, locale_t locale, int actual) {
    const int observed_errno = errno;
    errno = E2BIG;
    const int expected = atoi_l(text, locale);
    const int expected_errno = errno;
    return actual == expected && observed_errno == expected_errno;
}
/* Compare the complete native long result and native errno in the same live locale. */
static inline bool extra_long(const char *text, locale_t locale, long actual) {
    const int observed_errno = errno;
    errno = E2BIG;
    const long expected = atol_l(text, locale);
    const int expected_errno = errno;
    return actual == expected && observed_errno == expected_errno;
}
/* Compare the complete native long long result and native errno in the same live locale. */
static inline bool extra_long_long(const char *text, locale_t locale, long long actual) {
    const int observed_errno = errno;
    errno = E2BIG;
    const long long expected = atoll_l(text, locale);
    const int expected_errno = errno;
    return actual == expected && observed_errno == expected_errno;
}
/* Compare the complete native double result and native errno in the same live locale. */
static inline bool extra_double(const char *text, locale_t locale, double actual) {
    const int observed_errno = errno;
    errno = E2BIG;
    const double expected = atof_l(text, locale);
    const int expected_errno = errno;
    return actual == expected && !!signbit(actual) == !!signbit(expected) && observed_errno == expected_errno;
}
#endif
#endif
