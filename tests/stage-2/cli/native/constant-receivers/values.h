// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_CONSTANT_RECEIVER_VALUES_H
#define WOVE_CONSTANT_RECEIVER_VALUES_H
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

// Observe the complete unsigned word without relying on process-exit truncation.
static inline void fixture_unsigned(uint32_t value) {
	if (printf("%08" PRIx32 "\n", value) != 9) { abort(); }
}

// Conversion to unsigned preserves the complete signed two's-complement value.
static inline void fixture_signed(int32_t value) { fixture_unsigned((uint32_t)value); }
#endif
