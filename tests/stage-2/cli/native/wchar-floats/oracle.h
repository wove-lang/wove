// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_WCHAR_FLOAT_ORACLE_H
#define WOVE_WCHAR_FLOAT_ORACLE_H
#include <wchar.h>
#include <stdlib.h>
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <errno.h>
#include <float.h>
#include <math.h>
#include <locale.h>
#include <string.h>

// Give each isolated fixture process a known numeric grammar without changing production locale state.
static inline bool fixture_numeric_locale(void) {
    return setlocale(LC_NUMERIC, "C") != NULL;
}

// Put readable numeric continuation outside the declared view so a missing staging terminator is observable.
static inline uint32_t fixture_bound(wchar_t *output, size_t length, size_t count) {
    // Both physical tail elements remain inside fixture-owned storage but outside its logical input.
    if (count < 2 || length > count - 2 || length > UINT32_MAX) {
        return UINT32_MAX;
    }
    output[length] = L'9'; output[length + 1] = 0;
    return (uint32_t)length;
}

// Create wide native inputs and precision/boundary witnesses without assuming any long-double format.
static inline uint32_t fixture_input(uint32_t kind, uint32_t test, wchar_t *output, size_t count) {
    static const wchar_t *const inputs[] = {
        L" -?", L" +1.25!tail", L"-42.5", L"0x1.8p+2", L"", L"",
        L"-0", L"+0", L"", L"1e+99999!", L"-1e-99999", L"INFINITY!", L"-nan!", L"", L"", L""
    };
    // Reject invalid fixture selectors or storage before any authored native write.
    if (kind >= 3 || test >= sizeof inputs / sizeof *inputs || count < 6) {
        return UINT32_MAX;
    }
    // The following live element must not hide an embedded zero from the terminated-input guard.
    if (test == 5) {
        output[0] = L'1'; output[1] = L'2'; output[2] = 0; output[3] = L'9';
        return fixture_bound(output, 4, count);
    }
    // Format exact native values using the format appropriate to their actual C result identity.
    if (test == 8 || test >= 13) {
        int length = -1;
        // Each branch materializes its native type before passing the correctly promoted format operand.
        switch (kind) {
        case 0: {
            float value = test == 8 ? 1.0f + FLT_EPSILON : test == 13 ? FLT_MAX : test == 14 ? FLT_MIN : FLT_TRUE_MIN;
            length = swprintf(output, count, L"%a", (double)value);
            break;
        }
        case 1: {
            double value = test == 8 ? 1.0 + DBL_EPSILON : test == 13 ? DBL_MAX : test == 14 ? DBL_MIN : DBL_TRUE_MIN;
            length = swprintf(output, count, L"%a", value);
            break;
        }
        case 2: {
            long double value = test == 8 ? 1.0L + LDBL_EPSILON : test == 13 ? LDBL_MAX : test == 14 ? LDBL_MIN : LDBL_TRUE_MIN;
            length = swprintf(output, count, L"%La", value);
            break;
        }
        }
        return length < 0 ? UINT32_MAX : fixture_bound(output, (size_t)length, count);
    }
    size_t length = wcslen(inputs[test]);
    // The prefix copy leaves room for two independent physical canary elements.
    if (length > count - 2) {
        return UINT32_MAX;
    }
    memcpy(output, inputs[test], length * sizeof *output);
    return fixture_bound(output, length, count);
}

// Compare the entire original logical input and both physical boundary canaries after staging and cleanup.
static inline bool fixture_source(uint32_t kind, uint32_t test, const wchar_t *source, size_t count) {
    wchar_t reference[128];
    uint32_t length = fixture_input(kind, test, reference, 128);
    return length != UINT32_MAX && (size_t)length + 2 == count && memcmp(source, reference, count * sizeof *source) == 0;
}

// Compare wcstof's exact native value, sign, errno and element index against a separately terminated reference.
static inline bool fixture_float(uint32_t test, float value, uint32_t position, int32_t error, bool omitted) {
    wchar_t reference[128];
    uint32_t length = fixture_input(0, test, reference, 128);
    // Reconstruct only the declared logical input, rather than letting the physical continuation extend it.
    if (length == UINT32_MAX) {
        return false;
    }
    reference[length] = 0;
    wchar_t *end = NULL;
    errno = EDOM;
    float expected = wcstof(reference, omitted ? NULL : &end);
    int expected_errno = errno;
    bool same = (isnan(value) && isnan(expected)) || value == expected;
    return same && !!signbit(value) == !!signbit(expected) && error == expected_errno &&
        (omitted ? position == UINT32_MAX : position == (uint32_t)(end - reference));
}

// Compare wcstod's exact native value, sign, errno and element index against a separately terminated reference.
static inline bool fixture_double(uint32_t test, double value, uint32_t position, int32_t error, bool omitted) {
    wchar_t reference[128];
    uint32_t length = fixture_input(1, test, reference, 128);
    // Reconstruct only the declared logical input, rather than letting the physical continuation extend it.
    if (length == UINT32_MAX) {
        return false;
    }
    reference[length] = 0;
    wchar_t *end = NULL;
    errno = EDOM;
    double expected = wcstod(reference, omitted ? NULL : &end);
    int expected_errno = errno;
    bool same = (isnan(value) && isnan(expected)) || value == expected;
    return same && !!signbit(value) == !!signbit(expected) && error == expected_errno &&
        (omitted ? position == UINT32_MAX : position == (uint32_t)(end - reference));
}

// Compare wcstold's exact native value, sign, errno and element index against a separately terminated reference.
static inline bool fixture_long_double(uint32_t test, long double value, uint32_t position, int32_t error, bool omitted) {
    wchar_t reference[128];
    uint32_t length = fixture_input(2, test, reference, 128);
    // Reconstruct only the declared logical input, rather than letting the physical continuation extend it.
    if (length == UINT32_MAX) {
        return false;
    }
    reference[length] = 0;
    wchar_t *end = NULL;
    errno = EDOM;
    long double expected = wcstold(reference, omitted ? NULL : &end);
    int expected_errno = errno;
    bool same = (isnan(value) && isnan(expected)) || value == expected;
    return same && !!signbit(value) == !!signbit(expected) && error == expected_errno &&
        (omitted ? position == UINT32_MAX : position == (uint32_t)(end - reference));
}

#endif
