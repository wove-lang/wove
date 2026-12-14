// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_LOCALE_STRING_SEARCH_ORACLE_H
#define WOVE_LOCALE_STRING_SEARCH_ORACLE_H
#include <stdbool.h>
#include <stdint.h>
#include <locale.h>
#include <string.h>
#include <xlocale.h>
#include <errno.h>
// Keep ambient French rules distinct from an explicit or NULL/C call when installed.
static inline bool search_ambient(void) {
    if (setlocale(LC_ALL, "fr_FR.ISO8859-1") != NULL) return true;
    (void)setlocale(LC_ALL, "fr_FR.UTF-8");
    return false;
}
// Compare the actual native alias, absence, original-view offset and errno in the caller's reference locale.
static inline bool search_observe(const char *text, const char *needle, locale_t locale,
        char *observed, bool present, uint32_t position, int error) {
    errno = EDOM;
    char *expected = (strcasestr_l)(text, needle, locale);
    return error == errno && observed == expected && present == (expected != NULL) &&
        (!present || position == (uint32_t)(expected - text));
}
#endif
