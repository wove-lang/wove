// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <uchar.h>
#include <stdint.h>
#include <stddef.h>

// Compare the native UTF-16 code unit without choosing a Wove storage width.
static inline _Bool fixture_char16(char16_t value) { return value == (char16_t)0xd7ff; }
// Compare the native UTF-32 code unit at the Unicode upper scalar boundary.
static inline _Bool fixture_char32(char32_t value) { return value == (char32_t)0x10ffff; }
