/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_WIDE_TRANSFORM_H
#define WOVE_WIDE_TRANSFORM_H
#include "user.h"
#include <stdbool.h>
#include <stddef.h>
locale_t transform_locale(void);
unsigned int transform_limit(size_t required);
bool transform_prepare(const wchar_t *input, size_t width, size_t count,
                       locale_t locale, bool null_output);
bool transform_observe(const wchar_t *output, size_t width,
                       const wchar_t *input, size_t input_width,
                       size_t result, int error);
#endif
