/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_WIDE_END_COPY_H
#define WOVE_WIDE_END_COPY_H
#include <stdbool.h>
#include <stddef.h>
#include <wchar.h>
bool wide_end_prepare(const wchar_t *, size_t, size_t, const wchar_t *, size_t, size_t);
bool wide_end_observe(wchar_t *);
#endif
