// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_BYTE_PARAMETER_IDENTITY_H
#define WOVE_BYTE_PARAMETER_IDENTITY_H
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

static uintptr_t wove_byte_addresses[8];
static uint32_t wove_byte_lengths[8];

// Record address bits without retaining a pointer or reading outside the supplied view.
static inline void wove_capture_bytes(const uint8_t *bytes, uint32_t length, uint32_t slot) {
	// Each fixture names only the bounded observer slots.
	if (slot >= 8) { abort(); }
	wove_byte_addresses[slot] = (uintptr_t)bytes;
	wove_byte_lengths[slot] = length;
}

// Compare the current live view with the original allocation's address and extent.
static inline bool wove_same_bytes(const uint8_t *bytes, uint32_t length, uint32_t slot) {
	return slot < 8 && wove_byte_addresses[slot] == (uintptr_t)bytes && wove_byte_lengths[slot] == length;
}
#endif
