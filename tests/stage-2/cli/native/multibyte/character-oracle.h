// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_MULTIBYTE_CHARACTER_ORACLE_H
#define WOVE_MULTIBYTE_CHARACTER_ORACLE_H
#include <errno.h>
#include <locale.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// Select the portable C locale before independent static-state cases.
static inline bool fixture_character_c_locale(void) { return setlocale(LC_CTYPE, "C") != NULL && MB_CUR_MAX == 1; }
// Select an explicitly named UTF-8 locale when the host installs one.
static inline bool fixture_character_utf8_locale(void) {
    static const char *const names[] = {"C.UTF-8", "C.utf8", "en_US.UTF-8", "UTF-8"};
    // Try only explicitly named UTF-8 locales.
    for (size_t i = 0; i < sizeof names / sizeof names[0]; ++i) {
        if (setlocale(LC_CTYPE, names[i]) != NULL) { return true; }
    }
    return false;
}
// Return the native full-width count value for ignored-count reset tests.
static inline size_t fixture_character_size_max(void) { return SIZE_MAX; }
// Observe actual native pointer presence without reading a zero-extent input.
static inline bool fixture_character_input_present(const char *input, size_t count) {
    (void)count;
    return input != NULL;
}
// Populate fixed test bytes without depending on the target's signed char conversion rules.
static inline bool fixture_character_pattern(char *output, size_t capacity, int32_t scenario) {
    static const unsigned char valid[] = {0xc3, 0xa9};
    static const unsigned char invalid[] = {0xff};
    const unsigned char *source = scenario == 0 ? valid : invalid;
    size_t count = scenario == 0 ? sizeof valid : sizeof invalid;
    if (capacity < count) { return false; }
    memcpy(output, source, count);
    return true;
}
// Compare the native signed result and errno after resetting only mblen's anonymous state.
static inline bool fixture_character_mblen_matches(const char *input, size_t count, int32_t observed, int32_t error) {
    (void)mblen(NULL, 0);
    errno = 0;
    int expected = mblen(input, count);
    return expected == observed && errno == error;
}
// Compare the native result/error and read output only for a successful non-reset conversion.
static inline bool fixture_character_mbtowc_matches(const char *input, size_t count, bool output_present,
        int32_t observed, int32_t error, const wchar_t *actual) {
    (void)mbtowc(NULL, NULL, 0);
    wchar_t expected = 0;
    errno = 0;
    int result = mbtowc(output_present ? &expected : NULL, input, count);
    int expected_error = errno;
    if (result != observed || expected_error != error) { return false; }
    if (input != NULL && result >= 0 && output_present) { return actual != NULL && *actual == expected; }
    return actual == NULL;
}
#endif
