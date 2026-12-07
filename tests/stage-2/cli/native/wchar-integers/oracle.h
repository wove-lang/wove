// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_WCHAR_INTEGER_ORACLE_H
#define WOVE_WCHAR_INTEGER_ORACLE_H
#include <wchar.h>
#include <stdlib.h>
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <errno.h>
#include <limits.h>
#include <string.h>

// Generate independent typed input with native limits rather than assuming a native integer width.
static inline uint32_t fixture_input(uint32_t kind, uint32_t test, wchar_t *output, size_t count) {
    static const wchar_t *const inputs[] = {
        L" -?", L" -0x2a!", L"42", L"-1", L"", L"",
        L"", L"", L"-9999999999999999999999999999999999999999!",
        L"9999999999999999999999999999999999999999!", L"0b101!", L"077!"
    };
    // Every successful fixture input fits together with its own native terminator.
    if (kind >= 4 || test >= sizeof inputs / sizeof *inputs || count < 5) {
        return UINT32_MAX;
    }
    // Keep an embedded zero plus following data inside the supplied logical view for rejection tests.
    if (test == 5) {
        output[0] = L'1'; output[1] = L'2'; output[2] = 0; output[3] = L'9'; output[4] = 0;
        return 4;
    }
    // Format the actual native minimum and maximum under each exact declared result identity.
    if (test == 6 || test == 7) {
        int length = -1;
        // Each format consumes its matching native type; no substitute integer ABI is introduced.
        switch (kind) {
        case 0: length = swprintf(output, count, L"%ld", test == 6 ? LONG_MIN : LONG_MAX); break;
        case 1: length = swprintf(output, count, L"%lld", test == 6 ? LLONG_MIN : LLONG_MAX); break;
        case 2: length = swprintf(output, count, L"%lu", test == 6 ? 0UL : ULONG_MAX); break;
        case 3: length = swprintf(output, count, L"%llu", test == 6 ? 0ULL : ULLONG_MAX); break;
        }
        return length < 0 || (size_t)length >= count ? UINT32_MAX : (uint32_t)length;
    }
    size_t length = wcslen(inputs[test]);
    // Copy complete native elements and retain the independent reference's own terminator.
    if (length >= count) {
        return UINT32_MAX;
    }
    memcpy(output, inputs[test], (length + 1) * sizeof *output);
    return (uint32_t)length;
}

// Confirm the caller's whole logical input survived both staged conversion calls unchanged.
static inline bool fixture_source(uint32_t kind, uint32_t test, const wchar_t *source, size_t count) {
    wchar_t reference[128];
    uint32_t length = fixture_input(kind, test, reference, 128);
    return length != UINT32_MAX && length == count && memcmp(source, reference, count * sizeof *source) == 0;
}

// Compare wcstol's exact native result, errno and checked element position using separate storage.
static inline bool fixture_long(uint32_t test, int32_t base, long value,
    uint32_t position, int32_t error, bool omitted) {
    wchar_t reference[128];
    uint32_t length = fixture_input(0, test, reference, 128);
    // The oracle never parses an invalid or unterminated fixture-owned reference.
    if (length == UINT32_MAX) {
        return false;
    }
    wchar_t *end = NULL;
    errno = EDOM;
    long expected = wcstol(reference, omitted ? NULL : &end, base);
    return value == expected && error == errno &&
        (omitted ? position == UINT32_MAX : position == (uint32_t)(end - reference));
}

// Compare wcstoll's exact native result, errno and checked element position using separate storage.
static inline bool fixture_long_long(uint32_t test, int32_t base, long long value,
    uint32_t position, int32_t error, bool omitted) {
    wchar_t reference[128];
    uint32_t length = fixture_input(1, test, reference, 128);
    // The oracle never parses an invalid or unterminated fixture-owned reference.
    if (length == UINT32_MAX) {
        return false;
    }
    wchar_t *end = NULL;
    errno = EDOM;
    long long expected = wcstoll(reference, omitted ? NULL : &end, base);
    return value == expected && error == errno &&
        (omitted ? position == UINT32_MAX : position == (uint32_t)(end - reference));
}

// Compare wcstoul's exact native result, errno and checked element position using separate storage.
static inline bool fixture_ulong(uint32_t test, int32_t base, unsigned long value,
    uint32_t position, int32_t error, bool omitted) {
    wchar_t reference[128];
    uint32_t length = fixture_input(2, test, reference, 128);
    // The oracle never parses an invalid or unterminated fixture-owned reference.
    if (length == UINT32_MAX) {
        return false;
    }
    wchar_t *end = NULL;
    errno = EDOM;
    unsigned long expected = wcstoul(reference, omitted ? NULL : &end, base);
    return value == expected && error == errno &&
        (omitted ? position == UINT32_MAX : position == (uint32_t)(end - reference));
}

// Compare wcstoull's exact native result, errno and checked element position using separate storage.
static inline bool fixture_ulong_long(uint32_t test, int32_t base, unsigned long long value,
    uint32_t position, int32_t error, bool omitted) {
    wchar_t reference[128];
    uint32_t length = fixture_input(3, test, reference, 128);
    // The oracle never parses an invalid or unterminated fixture-owned reference.
    if (length == UINT32_MAX) {
        return false;
    }
    wchar_t *end = NULL;
    errno = EDOM;
    unsigned long long expected = wcstoull(reference, omitted ? NULL : &end, base);
    return value == expected && error == errno &&
        (omitted ? position == UINT32_MAX : position == (uint32_t)(end - reference));
}

#endif
