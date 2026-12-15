// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_TEST_MEMORY_WRITE_H
#define WOVE_TEST_MEMORY_WRITE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
bool write_prepare(const unsigned char *destination, size_t length, size_t start,
 const unsigned char *source, size_t width, size_t count, int32_t operation,
 int32_t character);
bool write_observe(void *result);
size_t write_huge_count(void);
size_t write_high_count(void);
#endif
