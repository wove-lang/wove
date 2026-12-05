// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_MULTIBYTE_PAIR_ORACLE_H
#define WOVE_MULTIBYTE_PAIR_ORACLE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <locale.h>
#include <errno.h>
struct fixture_scope { char *saved; int original_errno; };
static int fixture_live, fixture_drops;
static bool fixture_restored;
// Copy the process locale name before selecting C; this owns all mutable test locale setup.
static inline struct fixture_scope *fixture_scope_new(int mode) {
    int original_errno = errno;
    const char *selected = setlocale(LC_CTYPE, NULL);
    if (!selected) return NULL;
    struct fixture_scope *scope = malloc(sizeof(*scope));
    if (!scope) return NULL;
    size_t bytes = strlen(selected) + 1;
    scope->saved = malloc(bytes);
    if (!scope->saved) { free(scope); return NULL; }
    memcpy(scope->saved, selected, bytes);
    scope->original_errno = original_errno;
    const char *selected_new = mode ? setlocale(LC_CTYPE, "en_US.UTF-8") : setlocale(LC_CTYPE, "C");
    if (!selected_new && mode) selected_new = setlocale(LC_CTYPE, "C.UTF-8");
    if (!selected_new) { free(scope->saved); free(scope); return NULL; }
    fixture_live++;
    fixture_restored = false;
    return scope;
}
// Restore the exact locale and errno on both ordinary and early Wove scope cleanup.
static inline void fixture_scope_drop(struct fixture_scope *scope) {
    int original_errno = scope->original_errno;
    fixture_restored = setlocale(LC_CTYPE, scope->saved) != NULL;
    if (fixture_restored) fixture_restored = strcmp(setlocale(LC_CTYPE, NULL), scope->saved) == 0;
    free(scope->saved);
    free(scope);
    fixture_live--;
    fixture_drops++;
    errno = original_errno;
}
// Observe explicit cleanup counts without retaining any conversion state or source pointers.
static inline bool fixture_clean(int drops) { return fixture_live == 0 && fixture_drops == drops && fixture_restored; }
// Obtain an invalid candidate from the actual native wchar_t domain, not a guessed scalar width.
static inline wchar_t fixture_invalid_wchar(void) { return WCHAR_MAX; }
// Compare full native element output and untouched guards with an independent real conversion.
static inline bool fixture_mbs_result(int which, const wchar_t *actual, size_t visible,
        size_t capacity, bool absent, size_t result, int saved_errno) {
    const char *input = which == 0 ? "Ab" : which == 1 ? "" : "\xff";
    wchar_t reference[7];
    for (size_t i = 0; i < 7; ++i) reference[i] = 85;
    if (visible != 7 || capacity > 4) return false;
    errno = EDOM;
    size_t expected = mbstowcs(absent ? NULL : reference + 1, input, capacity);
    int expected_errno = errno;
    if (result != expected || saved_errno != expected_errno) return false;
    if (which == 3 && (absent || capacity)) {
        if (expected != SIZE_MAX || expected_errno != EILSEQ) return false;
    }
    for (size_t i = 0; i < 7; ++i) {
        bool guarded = absent || i == 0 || i >= 1 + capacity;
        if (guarded && actual[i] != 85) return false;
        if (expected != SIZE_MAX && actual[i] != reference[i]) return false;
    }
    return true;
}
// Stage a distinct native terminated input and compare byte counts, raw errors and output guards.
static inline bool fixture_wcs_result(int which, const char *actual, size_t visible,
        size_t capacity, bool absent, size_t result, int saved_errno) {
    wchar_t input[3] = {L'A', L'b', 0};
    if (which == 1) input[0] = 0;
    if (which >= 2) { input[0] = WCHAR_MAX; input[1] = 0; }
    char reference[7];
    memset(reference, 85, sizeof(reference));
    if (visible != 7 || capacity > 4) return false;
    errno = EDOM;
    size_t expected = wcstombs(absent ? NULL : reference + 1, input, capacity);
    int expected_errno = errno;
    if (result != expected || saved_errno != expected_errno) return false;
    if (which == 2 && (absent || capacity)) {
        if (expected != SIZE_MAX || expected_errno != EILSEQ) return false;
    }
    for (size_t i = 0; i < 7; ++i) {
        bool guarded = absent || i == 0 || i >= 1 + capacity;
        if (guarded && actual[i] != 85) return false;
        if (expected != SIZE_MAX && actual[i] != reference[i]) return false;
    }
    return true;
}
#endif
