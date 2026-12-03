// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_EXPRESSION_RECEIVER_COUNTER_H
#define WOVE_EXPRESSION_RECEIVER_COUNTER_H
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static uint32_t fixture_steps;

// A repeated or reordered native evaluation cannot silently produce the expected result.
static inline uint32_t fixture_next(uint32_t expected) {
	if (++fixture_steps != expected) { abort(); }
	return expected;
}

// Keep the runtime zero-divisor case dynamic while observing its original operand order.
static inline uint32_t fixture_zero(uint32_t expected) {
	(void)fixture_next(expected);
	return 0;
}

// Trapping programs retain a small native trace before the process exits.
static inline uint32_t fixture_trace(uint32_t expected) {
	uint32_t value = fixture_next(expected);
	(void)putchar((int)('0' + value));
	(void)fflush(stdout);
	return value;
}

// The caller observes the native evaluation count after the complete receiver chain.
static inline uint32_t fixture_count(void) { return fixture_steps; }
#endif
