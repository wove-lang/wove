/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "oracle.h"
#include <errno.h>
#include <string.h>

static struct tm saved_calendar;
static const struct tm *original_calendar;
static locale_t original_locale;

/* Acquire an actual named native LC_TIME locale, with ordinary canonical freelocale cleanup. */
locale_t calendar_locale(const char *name) {
    return newlocale(LC_TIME_MASK, name, (locale_t)0);
}

/* Preserve the original calendar address, its nine public values and the exact caller locale. */
static bool same_calendar(const struct tm *calendar, locale_t locale) {
    return calendar == original_calendar && locale == original_locale
        && calendar->tm_sec == saved_calendar.tm_sec
        && calendar->tm_min == saved_calendar.tm_min
        && calendar->tm_hour == saved_calendar.tm_hour
        && calendar->tm_mday == saved_calendar.tm_mday
        && calendar->tm_mon == saved_calendar.tm_mon
        && calendar->tm_year == saved_calendar.tm_year
        && calendar->tm_wday == saved_calendar.tm_wday
        && calendar->tm_yday == saved_calendar.tm_yday
        && calendar->tm_isdst == saved_calendar.tm_isdst;
}

#ifdef FIXTURE_WIDE_TIME
static wchar_t saved_format[64];

/* Derive only bounded fixture capacities from a complete native reference, retaining its original inputs. */
uint32_t calendar_wide_extent(const wchar_t *format, const struct tm *calendar, locale_t locale) {
    size_t width = wcslen(format);
    /* The fixture literals and outputs stay inside their recorded scratch storage. */
    if (width >= 64) {
        return 0;
    }
    wmemcpy(saved_format, format, width + 1);
    saved_calendar = *calendar;
    original_calendar = calendar;
    original_locale = locale;
    wchar_t output[64];
    size_t result = wcsftime_l(output, 64, saved_format, &saved_calendar, locale);
    return result <= 60 ? (uint32_t)result : 0;
}

/* Inspect only a complete nonempty key and guards beyond the writable wide-element prefix. */
bool calendar_wide_observe(const wchar_t *output, size_t width, size_t capacity,
                            const struct tm *calendar, locale_t locale, size_t result, int error) {
    /* Verify every fixture extent and original calendar before replaying its native call. */
    if (width != 66 || capacity > 64 || !same_calendar(calendar, locale)) {
        return false;
    }
    wchar_t expected[66];
    wmemset(expected, 85, 66);
    errno = EDOM;
    size_t wanted = wcsftime_l(expected + 1, capacity, saved_format, &saved_calendar, locale);
    int expected_errno = errno;
    /* Native zero grants no access to the permitted output, including an empty-format result. */
    if (result != wanted || error != expected_errno || output[0] != 85) {
        return false;
    }
    /* Elements after the explicit original capacity remain outside native write authority. */
    for (size_t index = capacity + 1; index < width; ++index) {
        /* Preserve complete native wide elements without narrowing their representation. */
        if (output[index] != 85) {
            return false;
        }
    }
    return wanted == 0 || (wanted < capacity && wmemcmp(output + 1, expected + 1, wanted + 1) == 0);
}
#else
static char saved_format[64];

/* Derive bounded fixture capacities while keeping the later API's result as native size_t. */
uint32_t calendar_char_extent(const char *format, const struct tm *calendar, locale_t locale) {
    size_t width = strlen(format);
    /* The fixture literals and outputs stay inside their recorded scratch storage. */
    if (width >= 64) {
        return 0;
    }
    memcpy(saved_format, format, width + 1);
    saved_calendar = *calendar;
    original_calendar = calendar;
    original_locale = locale;
    char output[64];
    size_t result = strftime_l(output, 64, saved_format, &saved_calendar, locale);
    return result <= 60 ? (uint32_t)result : 0;
}

/* Inspect only a complete nonempty byte string and guards outside the original capacity. */
bool calendar_char_observe(const char *output, size_t width, size_t capacity,
                            const struct tm *calendar, locale_t locale, size_t result, int error) {
    /* Verify every fixture extent and original calendar before replaying its native call. */
    if (width != 66 || capacity > 64 || !same_calendar(calendar, locale)) {
        return false;
    }
    char expected[66];
    memset(expected, 85, 66);
    errno = EDOM;
    size_t wanted = strftime_l(expected + 1, capacity, saved_format, &saved_calendar, locale);
    int expected_errno = errno;
    /* A native zero result leaves the permitted output unspecified. */
    if (result != wanted || error != expected_errno || output[0] != 85) {
        return false;
    }
    /* Never use a successful reference to inspect bytes outside its defined prefix. */
    for (size_t index = capacity + 1; index < width; ++index) {
        /* These suffix bytes remain defined even when native formatting returns zero. */
        if (output[index] != 85) {
            return false;
        }
    }
    return wanted == 0 || (wanted < capacity && memcmp(output + 1, expected + 1, wanted + 1) == 0);
}
#endif
