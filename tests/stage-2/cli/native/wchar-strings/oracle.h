// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_WIDE_STRINGS_ORACLE_H
#define WOVE_WIDE_STRINGS_ORACLE_H
#include <stdbool.h>
#include <stddef.h>
#include <time.h>
#include <wchar.h>
bool compare_observe(const wchar_t *left, const wchar_t *right, int result, int error);
bool format_observe(const wchar_t *actual, size_t width, size_t capacity,
 const wchar_t *format, const struct tm *calendar, size_t result, int error);
#endif
