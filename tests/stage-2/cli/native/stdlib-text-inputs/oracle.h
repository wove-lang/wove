// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_STDLIB_TEXT_ORACLE_H
#define WOVE_STDLIB_TEXT_ORACLE_H
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <locale.h>

#ifdef WOVE_TEST_A64L
// Compare the declared native Long result with the actual one-input libc call.
static inline bool fixture_a64l_matches(const char *text, long observed) {
    return observed == a64l(text);
}
#endif

#ifdef WOVE_TEST_RPMATCH
static char *fixture_saved_locale;
// This single-threaded fixture serializes all locale changes and response calls.
static inline bool fixture_response_locale_begin(void) {
    if (fixture_saved_locale != NULL) { return false; }
    const char *current = setlocale(LC_ALL, NULL);
    if (current == NULL) { return false; }
    size_t bytes = strlen(current) + 1;
    fixture_saved_locale = malloc(bytes);
    if (fixture_saved_locale == NULL) { return false; }
    memcpy(fixture_saved_locale, current, bytes);
    // Locale setup failure releases the saved state without entering the test.
    if (setlocale(LC_ALL, "C") == NULL) {
        free(fixture_saved_locale);
        fixture_saved_locale = NULL;
        return false;
    }
    return true;
}
// Restore and verify the complete locale snapshot on success and test mismatch.
static inline bool fixture_response_locale_end(void) {
    if (fixture_saved_locale == NULL) { return false; }
    const char *restored = setlocale(LC_ALL, fixture_saved_locale);
    bool result = restored != NULL && strcmp(restored, fixture_saved_locale) == 0;
    free(fixture_saved_locale);
    fixture_saved_locale = NULL;
    return result;
}
// Preserve all three signed native outcomes rather than interpreting nonzero as yes.
static inline bool fixture_rpmatch_matches(const char *response, int observed) {
    return observed == rpmatch(response);
}
#endif
#endif
