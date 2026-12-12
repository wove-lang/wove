// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_TEST_WCHAR_MEMORY_H
#define WOVE_TEST_WCHAR_MEMORY_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <wchar.h>
bool wide_prepare(const wchar_t *destination, size_t length, size_t start,
 const wchar_t *source, size_t width, size_t count, int32_t operation,
 wchar_t character);
bool wide_observe(wchar_t *result);
bool wide_search_prepare(const wchar_t *source, size_t width, wchar_t character, size_t count);
bool wide_search_observe(wchar_t *result);
size_t wide_huge_count(void);
#endif
