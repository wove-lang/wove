// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_RESTARTABLE_STRINGS_ORACLE_H
#define WOVE_RESTARTABLE_STRINGS_ORACLE_H
#include "restartable-oracle.h"
#define FIXTURE_STRING_CAPACITY 4u
#define FIXTURE_STRING_VISIBLE (FIXTURE_STRING_CAPACITY + 2u)

// Compare one original call, actual source slot update, raw results, state observation and complete guarded output.
static inline bool fixture_string_mbs(const char *before, const char *after, const wchar_t *actual,
        size_t visible, size_t count, bool query, mbstate_t *reference,
        size_t result, int saved_errno, int initial) {
    if (visible != FIXTURE_STRING_VISIBLE || (!query && count > FIXTURE_STRING_CAPACITY)) return false;
    wchar_t expected[FIXTURE_STRING_VISIBLE];
    // Every output element starts initialized, including both guards and the unused counted tail.
    for (size_t i = 0; i < visible; ++i) { expected[i] = 85; }
    const char *cursor = before;
    errno = EDOM;
    size_t converted = mbsrtowcs(query ? NULL : expected + 1, &cursor, count, reference);
    int conversion_errno = errno;
    if (result != converted || saved_errno != conversion_errno || after != cursor) return false;
    if (converted != SIZE_MAX && (initial != 0) != (mbsinit(reference) != 0)) return false;
    // Unspecified error output/state is not inspected; all bytes outside the supplied output prefix remain guarded.
    for (size_t i = 0; i < visible; ++i) {
        bool guarded = query || i == 0 || i >= 1 + count;
        if (guarded && actual[i] != 85) return false;
        if (converted != SIZE_MAX && actual[i] != expected[i]) return false;
    }
    return true;
}

// Compare native byte output and source advancement without assuming wchar_t width, locale encodings or errno values.
static inline bool fixture_string_wcs(const wchar_t *before, const wchar_t *after, const char *actual,
        size_t visible, size_t count, bool query, mbstate_t *reference,
        size_t result, int saved_errno, int initial) {
    if (visible != FIXTURE_STRING_VISIBLE || (!query && count > FIXTURE_STRING_CAPACITY)) return false;
    char expected[FIXTURE_STRING_VISIBLE];
    memset(expected, 85, sizeof(expected));
    const wchar_t *cursor = before;
    errno = EDOM;
    size_t converted = wcsrtombs(query ? NULL : expected + 1, &cursor, count, reference);
    int conversion_errno = errno;
    if (result != converted || saved_errno != conversion_errno || after != cursor) return false;
    if (converted != SIZE_MAX && (initial != 0) != (mbsinit(reference) != 0)) return false;
    // Preserve query no-write and complete prefix guards even on an encoding error.
    for (size_t i = 0; i < visible; ++i) {
        bool guarded = query || i == 0 || i >= 1 + count;
        if (guarded && actual[i] != 85) return false;
        if (converted != SIZE_MAX && actual[i] != expected[i]) return false;
    }
    return true;
}

// Replay only after the actual anonymous sequence completed its terminator and restored libc's initial state.
static inline bool fixture_string_mbs_anonymous(const char *before, const char *middle, const char *after,
        const wchar_t *first, const wchar_t *second, size_t visible,
        const size_t *results, const int32_t *errors) {
    if (visible != FIXTURE_STRING_VISIBLE || after != NULL) return false;
    wchar_t expected_first[FIXTURE_STRING_VISIBLE], expected_second[FIXTURE_STRING_VISIBLE];
    // Separate initialized native buffers keep the first call's unused bytes observable through the replay.
    for (size_t i = 0; i < visible; ++i) { expected_first[i] = 85; expected_second[i] = 85; }
    const char *cursor = before;
    errno = EDOM;
    size_t first_result = mbsrtowcs(expected_first + 1, &cursor, 1, NULL);
    int first_errno = errno;
    if (first_result == SIZE_MAX || cursor != middle || first_result != results[0] || first_errno != errors[0]) return false;
    errno = EDOM;
    size_t second_result = mbsrtowcs(expected_second + 1, &cursor, FIXTURE_STRING_CAPACITY, NULL);
    int second_errno = errno;
    if (second_result == SIZE_MAX || cursor != after || second_result != results[1] || second_errno != errors[1]) return false;
    // Native value comparisons avoid imposing any padding or object representation oracle.
    for (size_t i = 0; i < visible; ++i) {
        if (first[i] != expected_first[i] || second[i] != expected_second[i]) return false;
    }
    return true;
}

// Preserve original anonymous wide conversion sequencing, byte counts and both source slot publications.
static inline bool fixture_string_wcs_anonymous(const wchar_t *before, const wchar_t *middle, const wchar_t *after,
        const char *first, const char *second, size_t visible,
        const size_t *results, const int32_t *errors) {
    if (visible != FIXTURE_STRING_VISIBLE || after != NULL) return false;
    char expected_first[FIXTURE_STRING_VISIBLE], expected_second[FIXTURE_STRING_VISIBLE];
    memset(expected_first, 85, sizeof(expected_first));
    memset(expected_second, 85, sizeof(expected_second));
    const wchar_t *cursor = before;
    errno = EDOM;
    size_t first_result = wcsrtombs(expected_first + 1, &cursor, 1, NULL);
    int first_errno = errno;
    if (first_result == SIZE_MAX || cursor != middle || first_result != results[0] || first_errno != errors[0]) return false;
    errno = EDOM;
    size_t second_result = wcsrtombs(expected_second + 1, &cursor, FIXTURE_STRING_CAPACITY, NULL);
    int second_errno = errno;
    if (second_result == SIZE_MAX || cursor != after || second_result != results[1] || second_errno != errors[1]) return false;
    return memcmp(first, expected_first, visible) == 0 && memcmp(second, expected_second, visible) == 0;
}
#endif
