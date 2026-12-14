// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_INTTYPES_WIDE_ORACLE_H
#define WOVE_INTTYPES_WIDE_ORACLE_H
#include <stddef.h>
#include <errno.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <wchar.h>
#include <string.h>

// Generate original terminated inputs and native limits under their actual maximum-width identities.
static inline uint32_t fixture_input(uint32_t kind, uint32_t test, wchar_t *output, size_t count) {
    static const wchar_t *const inputs[] = {
        L" -?", L" -0x2a!", L"-42", L"-92233720368547758090!", L"0b101!", L"",
        L"", L"", L"-1", L"999999999999999999999999999999999999999999999999999999999999!",
        L"-999999999999999999999999999999999999999999999999999999999999!", L"", L"101010!", L"Z!", L"0x2a!", L"077!"
    };
    // Every reference and caller buffer includes its own real native terminator.
    if (kind >= 2 || test >= sizeof inputs / sizeof *inputs || count < 5) {
        return UINT32_MAX;
    }
    // Native conversion must stop at the first original NUL without rejecting or changing later data.
    if (test == 5) {
        output[0] = L'1'; output[1] = L'2'; output[2] = 0; output[3] = L'9'; output[4] = 0;
        return 4;
    }
    // The native formatter supplies exact boundaries without assuming intmax_t or uintmax_t widths.
    if (test == 6 || test == 7) {
        int length = kind == 0 ? swprintf(output, count, L"%jd", test == 6 ? INTMAX_MIN : INTMAX_MAX)
            : swprintf(output, count, L"%ju", test == 6 ? (uintmax_t)0 : UINTMAX_MAX);
        return length < 0 || (size_t)length >= count ? UINT32_MAX : (uint32_t)length;
    }
    const wchar_t *input = inputs[test];
    // Keep every original unsigned partial, complete and overflow control.
    if (kind == 1) {
        // These exact native spellings distinguish unsigned signs and overflow from the signed controls.
        switch (test) {
        case 1: input = L" +42!"; break;
        case 2: input = L"52"; break;
        case 3: input = L"184467440737095516160!"; break;
        }
    }
    size_t length = wcslen(input);
    // Copy complete native elements and the real native terminator within the fixture-owned capacity.
    if (length >= count) {
        return UINT32_MAX;
    }
    memcpy(output, input, (length + 1) * sizeof *output);
    return (uint32_t)length;
}

// Compare wcstoimax's complete value, errno and original native end pointer against independent storage.
static inline bool fixture_signed(uint32_t test, int32_t base, intmax_t result,
    wchar_t *actual_end, const wchar_t *source, size_t count, int32_t error, bool omitted) {
    wchar_t reference[128];
    uint32_t length = fixture_input(0, test, reference, 128);
    // Native end pointers are observed only for valid bases and genuinely terminated inputs.
    if (length == UINT32_MAX || count != (size_t)length + 1) {
        return false;
    }
    wchar_t *end = NULL;
    errno = EDOM;
    intmax_t expected = wcstoimax(reference, omitted ? NULL : &end, base);
    int expected_error = errno;
    return result == expected && error == expected_error &&
        (omitted ? actual_end == NULL : actual_end == source + (end - reference)) &&
        memcmp(source, reference, count * sizeof *source) == 0;
}

// Compare wcstoumax's complete value, errno and original native end pointer against independent storage.
static inline bool fixture_unsigned(uint32_t test, int32_t base, uintmax_t result,
    wchar_t *actual_end, const wchar_t *source, size_t count, int32_t error, bool omitted) {
    wchar_t reference[128];
    uint32_t length = fixture_input(1, test, reference, 128);
    // Native end pointers are observed only for valid bases and genuinely terminated inputs.
    if (length == UINT32_MAX || count != (size_t)length + 1) {
        return false;
    }
    wchar_t *end = NULL;
    errno = EDOM;
    uintmax_t expected = wcstoumax(reference, omitted ? NULL : &end, base);
    int expected_error = errno;
    return result == expected && error == expected_error &&
        (omitted ? actual_end == NULL : actual_end == source + (end - reference)) &&
        memcmp(source, reference, count * sizeof *source) == 0;
}

// Compare copied opaque native pointers without granting Wove element or position authority.
static inline bool fixture_same(wchar_t *left, wchar_t *right) {
    return left == right;
}

#endif
