/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_WIDE_COMPARISONS_H
#define WOVE_WIDE_COMPARISONS_H
#include "user.h"
#include <stdbool.h>
#include <stddef.h>

locale_t comparison_locale(void);
bool comparison_prepare(const wchar_t *left, size_t left_width,
                        const wchar_t *right, size_t right_width,
                        size_t count, locale_t locale);
bool comparison_observe(const wchar_t *left, size_t left_width,
                        const wchar_t *right, size_t right_width,
                        int result, int error);
size_t comparison_max(void);
#endif
