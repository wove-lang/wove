// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_REPLACE_ORDER_H
#define WOVE_REPLACE_ORDER_H
#include <stdint.h>
#include <stdio.h>

// Record each executed operand and return the independently supplied exact index.
static inline uint32_t fixture_index(uint32_t marker, uint32_t index) {
	putchar((int)('0' + marker));
	return index;
}

// Distinguish the replacement capture from both receiver and index evaluation.
static inline uint8_t fixture_value(void) {
	putchar('3');
	return 42;
}
#endif
