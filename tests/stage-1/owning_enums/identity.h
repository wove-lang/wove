// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_SEED_ENUM_IDENTITY_H
#define WOVE_SEED_ENUM_IDENTITY_H
#include <stdbool.h>
#include <stdint.h>
static uintptr_t original_rows;
static uint32_t original_count;
// Observe address bits without retaining a pointer or reading through a native alias.
static inline void capture_rows(const void *rows, uint32_t count) {
 original_rows = (uintptr_t)rows;
 original_count = count;
}
// Check the original initialized backing and extent after each payload transfer.
static inline bool same_rows(const void *rows, uint32_t count) {
 return original_rows == (uintptr_t)rows && original_count == count;
}
#endif
