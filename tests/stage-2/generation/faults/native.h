// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_STAGING_FAULT_NATIVE_H
#define WOVE_STAGING_FAULT_NATIVE_H

extern int getpid(void);

// The unused inline declaration requests the existing canonical and per-unit dependency checks.
static inline int staging_fault_unused(int value) {
	return value + 1;
}

#endif
