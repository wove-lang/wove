// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_LOCALE_CLASS_ORACLE_H
#define WOVE_LOCALE_CLASS_ORACLE_H
#include "user.h"
#include <stdbool.h>
#include <stdint.h>

static wctype_t (*volatile class_reference)(const char *, locale_t) = wctype_l;
static int (*volatile classification_reference)(wint_t, wctype_t, locale_t) = iswctype_l;

/* Keep an unknown-name zero control independent of Wove's optional conversion. */
static inline bool fixture_class_missing(const char *property, locale_t locale) {
    return class_reference(property, locale) == (wctype_t)0;
}

/* Compare exact native classification masks with an independently produced descriptor. */
static inline bool fixture_class_read(wint_t input, const char *property, locale_t locale, int32_t actual) {
    return classification_reference(input, class_reference(property, locale), locale) == actual;
}
#endif
