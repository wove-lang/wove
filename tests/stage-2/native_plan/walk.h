// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <stdint.h>
static int32_t walk_total;
static inline void walk_record(int32_t value) { walk_total += value; }
static inline int32_t walk_read(void) { return walk_total; }
