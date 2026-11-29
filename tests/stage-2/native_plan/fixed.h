// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <stdint.h>
#include <stddef.h>
#define FIXED_BASE 20
static inline int32_t fixed_calculate(int32_t hidden, int32_t value, const char **tail) {
	return tail == NULL ? hidden + value : 0;
}
