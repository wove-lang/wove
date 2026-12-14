/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_INTEGER_LOCALE_ORACLE_H
#define WOVE_INTEGER_LOCALE_ORACLE_H
#include "user.h"
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
static uint8_t extra_saved[512];
static const uint8_t *extra_original;
static uint32_t extra_length;
/* Acquire a real numeric/character locale without changing the global locale. */
static inline locale_t extra_locale(const char *name) {
    return newlocale(LC_CTYPE_MASK | LC_NUMERIC_MASK, name, (locale_t)0);
}
/* Capture every original input byte and pointer before the independently checked native call. */
static inline bool extra_prepare(const uint8_t *input, uint32_t length) {
    if (length == 0 || length > sizeof(extra_saved)) { return false; }
    memcpy(extra_saved, input, length);
    extra_original = input;
    extra_length = length;
    errno = 0;
    return true;
}
/* Compare the complete native long value, errno, actual stopping pointer and original input. */
static inline bool extra_strtol_l(long actual, int error, char *end,
    char *old, const uint8_t *input, uint32_t length, int base, locale_t locale) {
    const int saved_errno = errno;
    char *expected_end = old;
    errno = 0;
    const long expected = strtol_l((const char *)input, &expected_end, base, locale);
    const int expected_errno = errno;
    errno = saved_errno;
    return actual == expected && error == expected_errno && end == expected_end
        && input == extra_original && length == extra_length
        && memcmp(input, extra_saved, length) == 0;
}
/* Compare the complete native long value, errno, unchanged caller slot and original input. */
static inline bool extra_strtol_l_absent(long actual, int error, char *end,
    char *old, const uint8_t *input, uint32_t length, int base, locale_t locale) {
    const int saved_errno = errno;
    errno = 0;
    const long expected = strtol_l((const char *)input, NULL, base, locale);
    const int expected_errno = errno;
    errno = saved_errno;
    return actual == expected && error == expected_errno && end == old
        && input == extra_original && length == extra_length
        && memcmp(input, extra_saved, length) == 0;
}
/* Compare the complete native long long value, errno, actual stopping pointer and original input. */
static inline bool extra_strtoll_l(long long actual, int error, char *end,
    char *old, const uint8_t *input, uint32_t length, int base, locale_t locale) {
    const int saved_errno = errno;
    char *expected_end = old;
    errno = 0;
    const long long expected = strtoll_l((const char *)input, &expected_end, base, locale);
    const int expected_errno = errno;
    errno = saved_errno;
    return actual == expected && error == expected_errno && end == expected_end
        && input == extra_original && length == extra_length
        && memcmp(input, extra_saved, length) == 0;
}
/* Compare the complete native long long value, errno, unchanged caller slot and original input. */
static inline bool extra_strtoll_l_absent(long long actual, int error, char *end,
    char *old, const uint8_t *input, uint32_t length, int base, locale_t locale) {
    const int saved_errno = errno;
    errno = 0;
    const long long expected = strtoll_l((const char *)input, NULL, base, locale);
    const int expected_errno = errno;
    errno = saved_errno;
    return actual == expected && error == expected_errno && end == old
        && input == extra_original && length == extra_length
        && memcmp(input, extra_saved, length) == 0;
}
/* Compare the complete native unsigned long value, errno, actual stopping pointer and original input. */
static inline bool extra_strtoul_l(unsigned long actual, int error, char *end,
    char *old, const uint8_t *input, uint32_t length, int base, locale_t locale) {
    const int saved_errno = errno;
    char *expected_end = old;
    errno = 0;
    const unsigned long expected = strtoul_l((const char *)input, &expected_end, base, locale);
    const int expected_errno = errno;
    errno = saved_errno;
    return actual == expected && error == expected_errno && end == expected_end
        && input == extra_original && length == extra_length
        && memcmp(input, extra_saved, length) == 0;
}
/* Compare the complete native unsigned long value, errno, unchanged caller slot and original input. */
static inline bool extra_strtoul_l_absent(unsigned long actual, int error, char *end,
    char *old, const uint8_t *input, uint32_t length, int base, locale_t locale) {
    const int saved_errno = errno;
    errno = 0;
    const unsigned long expected = strtoul_l((const char *)input, NULL, base, locale);
    const int expected_errno = errno;
    errno = saved_errno;
    return actual == expected && error == expected_errno && end == old
        && input == extra_original && length == extra_length
        && memcmp(input, extra_saved, length) == 0;
}
/* Compare the complete native unsigned long long value, errno, actual stopping pointer and original input. */
static inline bool extra_strtoull_l(unsigned long long actual, int error, char *end,
    char *old, const uint8_t *input, uint32_t length, int base, locale_t locale) {
    const int saved_errno = errno;
    char *expected_end = old;
    errno = 0;
    const unsigned long long expected = strtoull_l((const char *)input, &expected_end, base, locale);
    const int expected_errno = errno;
    errno = saved_errno;
    return actual == expected && error == expected_errno && end == expected_end
        && input == extra_original && length == extra_length
        && memcmp(input, extra_saved, length) == 0;
}
/* Compare the complete native unsigned long long value, errno, unchanged caller slot and original input. */
static inline bool extra_strtoull_l_absent(unsigned long long actual, int error, char *end,
    char *old, const uint8_t *input, uint32_t length, int base, locale_t locale) {
    const int saved_errno = errno;
    errno = 0;
    const unsigned long long expected = strtoull_l((const char *)input, NULL, base, locale);
    const int expected_errno = errno;
    errno = saved_errno;
    return actual == expected && error == expected_errno && end == old
        && input == extra_original && length == extra_length
        && memcmp(input, extra_saved, length) == 0;
}
#endif
