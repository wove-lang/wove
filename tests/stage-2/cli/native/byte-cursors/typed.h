/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_TYPED_ARRAY_CURSOR_H
#define WOVE_TYPED_ARRAY_CURSOR_H
#include <stdbool.h>
#include <stdint.h>
#include <wchar.h>
typedef uint32_t typed_word;
typedef double typed_real;
bool typed_word_original(const typed_word *, const typed_word *, uint32_t, uint32_t);
bool typed_wide_original(const wchar_t *, const wchar_t *, uint32_t, uint32_t);
bool typed_real_original(const typed_real *, const typed_real *, uint32_t, uint32_t);
typed_real typed_real_value(void);
uint32_t typed_index(void);
uint32_t typed_order(void);
typed_word typed_word_value(const typed_word *);
int32_t typed_forbidden(const typed_word *);
int32_t typed_bad_stride(void);
int32_t typed_bad_alignment(void);
int32_t typed_bad_extent(void);
int32_t typed_bad_address(void);
#endif
