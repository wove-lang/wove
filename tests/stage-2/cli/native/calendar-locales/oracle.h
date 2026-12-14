/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_CALENDAR_LOCALES_H
#define WOVE_CALENDAR_LOCALES_H
#include "user.h"
#include <stdbool.h>
#include <stdint.h>
locale_t calendar_locale(const char *name);
uint32_t calendar_wide_extent(const wchar_t *format, const struct tm *calendar, locale_t locale);
uint32_t calendar_char_extent(const char *format, const struct tm *calendar, locale_t locale);
bool calendar_wide_observe(const wchar_t *output, size_t width, size_t capacity,
                            const struct tm *calendar, locale_t locale, size_t result, int error);
bool calendar_char_observe(const char *output, size_t width, size_t capacity,
                            const struct tm *calendar, locale_t locale, size_t result, int error);
#endif
