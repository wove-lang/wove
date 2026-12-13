// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_WIDE_COPY_ORACLE_H
#define WOVE_WIDE_COPY_ORACLE_H
#include <stdbool.h>
#include <stddef.h>
#include <wchar.h>
// Capture complete original arrays and the independent native copy result.
bool wide_copy_prepare(const wchar_t *destination, size_t length, size_t start,
 const wchar_t *source, size_t width, size_t count);
// Check actual result identity, full destination/guards, source and errno.
bool wide_copy_observe(wchar_t *result);
// Recheck the retained destination result after the unrelated source retires.
bool wide_copy_result(wchar_t *result);
#endif
