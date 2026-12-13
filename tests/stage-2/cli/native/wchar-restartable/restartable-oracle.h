// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_RESTARTABLE_ORACLE_H
#define WOVE_RESTARTABLE_ORACLE_H
#include "oracle.h"

// Construct the exact native Char representation of one fixture byte on either signed-char target.
static inline char fixture_byte(uint32_t value) { return (char)(unsigned char)value; }

// Compare one original call and its state observation against an independent caller-owned native state.
static inline bool fixture_len(const char *input, size_t count, mbstate_t *reference,
        size_t actual, int actual_errno, int initial) {
    errno = EDOM;
    size_t expected = mbrlen(input, count, reference);
    int expected_errno = errno;
    if (actual != expected || actual_errno != expected_errno) return false;
    if (expected != (size_t)-1 && (initial != 0) != (mbsinit(reference) != 0)) return false;
    return true;
}

// Check scalar output and both guards, including incomplete, invalid, suppressed and reset writes.
static inline bool fixture_wc(const char *input, size_t count, mbstate_t *reference,
        bool absent_output, size_t actual, int actual_errno, int initial,
        wchar_t before, wchar_t value, wchar_t after) {
    wchar_t output[3] = {85, 85, 85};
    errno = EDOM;
    size_t expected = mbrtowc(absent_output ? NULL : output + 1, input, count, reference);
    int expected_errno = errno;
    if (actual != expected || actual_errno != expected_errno) return false;
    if (expected != (size_t)-1 && (initial != 0) != (mbsinit(reference) != 0)) return false;
    return before == output[0] && value == output[1] && after == output[2];
}

// Replay each anonymous-state sequence only after Wove completes it; each explicit reset starts an independent comparison.
static inline bool fixture_anonymous(const size_t *results, const int32_t *errors,
        wchar_t before, wchar_t value, wchar_t after, wchar_t partial) {
    const char first[1] = {'\xc3'}, second[1] = {'\xa9'};
    size_t expected[6];
    int expected_errno[6];
    wchar_t reference[3] = {85, 85, 85};
    errno = EDOM;
    expected[0] = mbrlen(NULL, SIZE_MAX, NULL); expected_errno[0] = errno;
    errno = EDOM;
    expected[1] = mbrlen(first, 1, NULL); expected_errno[1] = errno;
    errno = EDOM;
    expected[2] = mbrlen(second, 1, NULL); expected_errno[2] = errno;
    errno = EDOM;
    expected[3] = mbrtowc(NULL, NULL, SIZE_MAX, NULL); expected_errno[3] = errno;
    errno = EDOM;
    expected[4] = mbrtowc(reference + 1, first, 1, NULL); expected_errno[4] = errno;
    wchar_t partial_expected = reference[1];
    errno = EDOM;
    expected[5] = mbrtowc(reference + 1, second, 1, NULL); expected_errno[5] = errno;
    // Compare every full-width result and errno, independently of native sentinel representation.
    for (size_t i = 0; i < 6; ++i) {
        if (results[i] != expected[i] || errors[i] != expected_errno[i]) return false;
    }
    return partial == partial_expected && before == reference[0]
        && value == reference[1] && after == reference[2];
}
// Compare the complete caller buffer, raw result and errno with independent original native state.
static inline bool fixture_encode(const char *actual, size_t visible, wchar_t character,
        mbstate_t *reference, bool absent, size_t result, int actual_errno, int initial) {
    if (visible != (size_t)MB_CUR_MAX + 2) return false;
    char *expected = malloc(visible);
    if (!expected) return false;
    memset(expected, 85, visible);
    errno = EDOM;
    size_t converted = wcrtomb(absent ? NULL : expected + 1, character, reference);
    int expected_errno = errno;
    bool same = result == converted && actual_errno == expected_errno;
    if (converted != (size_t)-1) {
        same = same && (initial != 0) == (mbsinit(reference) != 0)
            && memcmp(actual, expected, visible) == 0;
    }
    // Error leaves output/state unspecified; the byte beyond the maximum native write remains guarded.
    same = same && actual[0] == 85 && actual[visible - 1] == 85;
    free(expected);
    return same;
}

// Replay anonymous encoding only after the actual Wove sequence is complete, including explicit reset operations.
static inline bool fixture_encode_anonymous(const char *first, const char *second,
        size_t visible, wchar_t character, const size_t *results, const int32_t *errors) {
    if (visible != (size_t)MB_CUR_MAX + 2) return false;
    char *expected_first = malloc(visible), *expected_second = malloc(visible);
    if (!expected_first || !expected_second) { free(expected_first); free(expected_second); return false; }
    memset(expected_first, 85, visible);
    memset(expected_second, 85, visible);
    size_t expected[4];
    int expected_errno[4];
    errno = EDOM;
    expected[0] = wcrtomb(NULL, character, NULL); expected_errno[0] = errno;
    errno = EDOM;
    expected[1] = wcrtomb(expected_first + 1, character, NULL); expected_errno[1] = errno;
    errno = EDOM;
    expected[2] = wcrtomb(expected_second + 1, 0, NULL); expected_errno[2] = errno;
    errno = EDOM;
    expected[3] = wcrtomb(NULL, character, NULL); expected_errno[3] = errno;
    bool same = true;
    // Keep every native result and errno full-width and compare all successfully written bytes and guards.
    for (size_t i = 0; i < 4; ++i) {
        if (results[i] != expected[i] || errors[i] != expected_errno[i]) same = false;
    }
    same = same && expected[1] != (size_t)-1 && expected[2] != (size_t)-1
        && memcmp(first, expected_first, visible) == 0
        && memcmp(second, expected_second, visible) == 0;
    free(expected_first);
    free(expected_second);
    return same;
}
#endif
