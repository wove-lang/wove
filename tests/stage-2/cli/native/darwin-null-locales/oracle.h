// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_DARWIN_NULL_LOCALE_ORACLE_H
#define WOVE_DARWIN_NULL_LOCALE_ORACLE_H
#include <stdbool.h>
#include <locale.h>
#include <wchar.h>
// Exercise NULL/C independently of process-global French rules when installed.
static inline void ambient_prepare(void) {
    (void)setlocale(LC_ALL, "fr_FR.UTF-8");
}
// Preserve the complete native extended floating result in comparisons.
static inline bool same_extended(long double left, long double right) { return left == right; }
// Compare the actual original byte stopping pointers, without creating an interior relation.
static inline bool same_byte_end(char *left, char *right) { return left == right; }
// Compare the actual original wide stopping pointers without granting a view or position.
static inline bool same_wide_end(wchar_t *left, wchar_t *right) { return left == right; }
#endif
