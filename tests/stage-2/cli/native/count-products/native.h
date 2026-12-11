// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_NATIVE_COUNT_PRODUCTS_H
#define WOVE_NATIVE_COUNT_PRODUCTS_H
#include <stddef.h>
#include <stdint.h>
uintptr_t count_identity(const size_t *count);
size_t count_width(void);
size_t count_max(void);
int count_read(const void *input, size_t *count, size_t width, uintptr_t identity);
int count_write(void *input, size_t *count, size_t width, uintptr_t identity);
int count_optional_pair(unsigned char *unused, const void *input, size_t *count, size_t width);
int count_pair(size_t *count, const void *left, size_t width, void *right, uintptr_t identity);
int count_signed(const void *input, int64_t *count, int64_t width);
int count_zero(const void *input, size_t *count, size_t width);
int count_typed(unsigned char *input, size_t *count);
const void *count_typed_result(const unsigned char *input, size_t *count, size_t width, uintptr_t identity);
int count_typed_read(const unsigned char *input, size_t *count, uintptr_t identity);
int count_typed_signed(const unsigned char *input, int64_t *count);
int count_value(const void *input, size_t count, size_t width);
#endif
