// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef FIXTURE_EXTENT_COUNTS_H
#define FIXTURE_EXTENT_COUNTS_H
#include <stdint.h>
#define FIXTURE_COUNT 4u
#define FIXTURE_HUGE (UINT64_C(0x100000000) + FIXTURE_COUNT)
#define FIXTURE_NEGATIVE (-1)
#define FIXTURE_ZERO 0u
enum { count = 99 };
#endif
