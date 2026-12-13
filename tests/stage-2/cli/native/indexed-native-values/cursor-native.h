// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_INDEXED_SCALAR_CURSOR_H
#define WOVE_INDEXED_SCALAR_CURSOR_H
#include "native.h"
#include <wchar.h>
#include <errno.h>
void fixture_order_reset(void);
uint32_t fixture_index(void);
size_t fixture_later_count(void);
bool fixture_ordered(void);
bool fixture_number_cursor(NativeNumber *, const char *, uint32_t);
bool fixture_real_cursor(NativeReal *, const char *, uint32_t);
bool fixture_wide_pair(wchar_t *, const wchar_t *);
int fixture_scalar_forbidden(wchar_t *, const char *);
const char *fixture_forbidden_source(const char *);
#endif
