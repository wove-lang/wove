/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <stdbool.h>
#include <locale.h>
#include <wctype.h>
#ifdef __APPLE__
#include <xlocale.h>
#endif

/* Compare an actual transformation with a fresh native lookup in the same locale. */
static inline bool fixture_transform_read(wint_t input, const char *property,
        locale_t locale, wint_t actual) {
    const wctrans_t descriptor = wctrans_l(property, locale);
    return descriptor != (wctrans_t)0 && towctrans_l(input, descriptor, locale) == actual;
}

/* Check the native absence result without exporting descriptor bits to Wove. */
static inline bool fixture_transform_missing(const char *property, locale_t locale) {
    return wctrans_l(property, locale) == (wctrans_t)0;
}
