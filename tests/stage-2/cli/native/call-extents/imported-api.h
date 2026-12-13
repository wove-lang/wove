// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_IMPORTED_COUNT_API_H
#define WOVE_IMPORTED_COUNT_API_H
// This header deliberately does not include the native value provider.
enum { Capacity = 1 };
int fixture_fill_one(char *output);
int fixture_fill(char *output, int token);
int fixture_select(unsigned int count);
unsigned int fixture_reads(void);
#endif
