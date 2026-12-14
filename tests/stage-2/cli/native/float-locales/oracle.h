// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_FLOAT_LOCALE_ORACLE_H
#define WOVE_FLOAT_LOCALE_ORACLE_H
#include "user.h"
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <errno.h>
#include <float.h>
#include <math.h>

// Give only fixture formatting a stable numeric grammar; parser calls still receive independent explicit locales.
static inline bool fixture_format_locale(void) {
    return setlocale(LC_NUMERIC, "C") != NULL;
}

// Create a real independent numeric and character locale without replacing the process locale.
static inline locale_t fixture_locale(const char *name) {
    return newlocale(LC_CTYPE_MASK | LC_NUMERIC_MASK, name, (locale_t)0);
}

// Generate genuinely terminated original byte input, native precision/range witnesses and preserved trailing data.
static inline uint32_t fixture_input(uint32_t kind, uint32_t test, uint8_t *output, uint32_t count) {
    static const char *const inputs[] = {
        " -?", " +1.25!tail", "-42.5", "0x1.8p+2", "", "", "-0", "+0", "",
        "1e+99999!", "-1e-99999", "INFINITY!", "-nan!", "", "", "", "1,25!"
    };
    // Every authored write remains in the caller's actual fixture-owned buffer.
    if (kind >= 3 || test >= sizeof inputs / sizeof *inputs || count < 7) {
        return UINT32_MAX;
    }
    size_t length;
    // A real early NUL must terminate parsing without changing the later live bytes.
    if (test == 5) {
        output[0] = '1'; output[1] = '2'; output[2] = 0; output[3] = '9';
        length = 4;
    } else if (test == 8 || (test >= 13 && test <= 15)) {
        int written = -1;
        // Match native variadic promotion and preserve the actual long-double format and precision.
        switch (kind) {
        case 0: {
            float value = test == 8 ? 1.0f + FLT_EPSILON : test == 13 ? FLT_MAX : test == 14 ? FLT_MIN : FLT_TRUE_MIN;
            written = snprintf((char *)output, count, "%a", (double)value);
            break;
        }
        case 1: {
            double value = test == 8 ? 1.0 + DBL_EPSILON : test == 13 ? DBL_MAX : test == 14 ? DBL_MIN : DBL_TRUE_MIN;
            written = snprintf((char *)output, count, "%a", value);
            break;
        }
        case 2: {
            long double value = test == 8 ? 1.0L + LDBL_EPSILON : test == 13 ? LDBL_MAX : test == 14 ? LDBL_MIN : LDBL_TRUE_MIN;
            written = snprintf((char *)output, count, "%La", value);
            break;
        }
        }
        // Failed or truncated formatting never reaches a native parser.
        if (written < 0 || (size_t)written > count - 3) {
            return UINT32_MAX;
        }
        length = (size_t)written;
    } else {
        length = strlen(inputs[test]);
        // Reserve an original terminator and two following live canaries.
        if (length > count - 3) {
            return UINT32_MAX;
        }
        memcpy(output, inputs[test], length);
    }
    output[length] = 0; output[length + 1] = '9'; output[length + 2] = 0;
    return (uint32_t)length;
}

// Compare strtof_l with a direct native call in the same live locale on independent original storage.
static inline bool fixture_float(uint32_t test, float value, char *actual_end,
    const uint8_t *source, uint32_t count, int32_t error, bool omitted, uint32_t position, uint8_t stop, locale_t locale) {
    uint8_t reference[128];
    uint32_t length = fixture_input(0, test, reference, 128);
    // Native conversion is observed only on the complete genuinely terminated original input.
    if (length == UINT32_MAX || length + 3 != count) {
        return false;
    }
    char *end = NULL;
    errno = EDOM;
    float expected = strtof_l((const char *)reference, omitted ? NULL : &end, locale);
    int expected_errno = errno;
    bool same = (isnan(value) && isnan(expected)) || value == expected;
    bool pointer = omitted ? actual_end == NULL && position == UINT32_MAX
        : actual_end == (const char *)source + (end - (char *)reference)
            && position == (uint32_t)(end - (char *)reference) && stop == (uint8_t)*end;
    return same && !!signbit(value) == !!signbit(expected) && error == expected_errno && pointer
        && memcmp(source, reference, count) == 0;
}

// Compare strtod_l with a direct native call in the same live locale on independent original storage.
static inline bool fixture_double(uint32_t test, double value, char *actual_end,
    const uint8_t *source, uint32_t count, int32_t error, bool omitted, uint32_t position, uint8_t stop, locale_t locale) {
    uint8_t reference[128];
    uint32_t length = fixture_input(1, test, reference, 128);
    // Native conversion is observed only on the complete genuinely terminated original input.
    if (length == UINT32_MAX || length + 3 != count) {
        return false;
    }
    char *end = NULL;
    errno = EDOM;
    double expected = strtod_l((const char *)reference, omitted ? NULL : &end, locale);
    int expected_errno = errno;
    bool same = (isnan(value) && isnan(expected)) || value == expected;
    bool pointer = omitted ? actual_end == NULL && position == UINT32_MAX
        : actual_end == (const char *)source + (end - (char *)reference)
            && position == (uint32_t)(end - (char *)reference) && stop == (uint8_t)*end;
    return same && !!signbit(value) == !!signbit(expected) && error == expected_errno && pointer
        && memcmp(source, reference, count) == 0;
}

// Compare strtold_l with a direct native call in the same live locale on independent original storage.
static inline bool fixture_long_double(uint32_t test, long double value, char *actual_end,
    const uint8_t *source, uint32_t count, int32_t error, bool omitted, uint32_t position, uint8_t stop, locale_t locale) {
    uint8_t reference[128];
    uint32_t length = fixture_input(2, test, reference, 128);
    // Native conversion is observed only on the complete genuinely terminated original input.
    if (length == UINT32_MAX || length + 3 != count) {
        return false;
    }
    char *end = NULL;
    errno = EDOM;
    long double expected = strtold_l((const char *)reference, omitted ? NULL : &end, locale);
    int expected_errno = errno;
    bool same = (isnan(value) && isnan(expected)) || value == expected;
    bool pointer = omitted ? actual_end == NULL && position == UINT32_MAX
        : actual_end == (const char *)source + (end - (char *)reference)
            && position == (uint32_t)(end - (char *)reference) && stop == (uint8_t)*end;
    return same && !!signbit(value) == !!signbit(expected) && error == expected_errno && pointer
        && memcmp(source, reference, count) == 0;
}

// Compare captured native pointer bits after a separate null-output call.
static inline bool fixture_same(char *left, char *right) {
    return left == right;
}

#endif
