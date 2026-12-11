// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_ARRAY_SPARE_NATIVE_H
#define WOVE_ARRAY_SPARE_NATIVE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
void capture(const int32_t *data, const size_t *count);
size_t width(bool invalid);
uint64_t count_value(void);
int32_t append_one(int32_t *data, size_t *count, size_t width);
int32_t inspect_two(int32_t *data, uint64_t count);
int32_t inspect_zero(int32_t *data, uint32_t count);
int32_t signed_count(int32_t *data, int64_t *count);
int32_t huge_spare(int32_t *data, uint32_t count);
#endif
