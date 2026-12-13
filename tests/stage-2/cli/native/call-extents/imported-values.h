// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_IMPORTED_COUNT_VALUES_H
#define WOVE_IMPORTED_COUNT_VALUES_H
#include <stddef.h>
size_t fixture_live_limit(void);
enum { PRIVATE_COUNT = 1 };
#define LIVE_COUNT (fixture_live_limit())
#endif
