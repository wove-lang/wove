/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_DARWIN_WIDE_LOCALE_FIXTURE_H
#define WOVE_DARWIN_WIDE_LOCALE_FIXTURE_H
#include "user.h"
#include <stdbool.h>
#include <stdint.h>
#ifdef __APPLE__

/* Acquire an actual named native character locale with ordinary canonical freelocale cleanup. */
static inline locale_t extra_locale(const char *name) {
    return newlocale(LC_CTYPE_MASK, name, (locale_t)0);
}

/* Preserve the complete signed native display-width result in the same explicit locale. */
static inline bool extra_scalar_width(wchar_t input, locale_t locale, int actual) {
    return actual == wcwidth_l(input, locale);
}

/* Compare all six native integer masks without normalizing their magnitudes to booleans. */
static inline bool extra_classes(wint_t input, locale_t locale, int hex,
                                 int ideogram, int number, int phonogram,
                                 int rune, int special) {
    return hex == iswhexnumber_l(input, locale)
        && ideogram == iswideogram_l(input, locale)
        && number == iswnumber_l(input, locale)
        && phonogram == iswphonogram_l(input, locale)
        && rune == iswrune_l(input, locale)
        && special == iswspecial_l(input, locale);
}

static const wchar_t *width_original;
static size_t width_length;
static wchar_t width_snapshot[9];

/* Snapshot only the fixture's original view, leaving the later native count unconstrained. */
static inline bool extra_width_prepare(const wchar_t *input, size_t width) {
    /* Fixture storage is bounded independently of the caller's full native maximum count. */
    if (!input || width > 8) {
        return false;
    }
    width_original = input;
    width_length = width;
    wmemcpy(width_snapshot, input, width);
    width_snapshot[width] = L'\0';
    return true;
}

/* Check original cursor identity, every original element and an independent count-preserving call. */
static inline bool extra_counted_width(const wchar_t *input, size_t count,
                                       locale_t locale, int actual) {
    return input == width_original
        && wmemcmp(input, width_snapshot, width_length) == 0
        && actual == wcswidth_l(width_snapshot, count, locale);
}

/* Obtain the actual target-native maximum without assuming size_t's width. */
static inline size_t extra_max(void) {
    return SIZE_MAX;
}

/* Check the full native count value before using it with an early-terminated input. */
static inline bool extra_is_max(size_t count) {
    return count == SIZE_MAX;
}
#endif
#endif
