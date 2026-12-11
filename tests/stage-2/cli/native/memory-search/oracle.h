// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_TEST_MEMORY_SEARCH_H
#define WOVE_TEST_MEMORY_SEARCH_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
// Establish a shared native errno before each bridge observation.
void memory_prepare(void);
// Compare the actual result with a separate native translation unit.
bool memory_observe(const void *input, size_t count, const void *needle,
 size_t width, int32_t character, int32_t operation, void *observed, bool present, uint32_t position);
#endif
