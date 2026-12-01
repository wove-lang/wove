// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// Supply a stable default when no compiler flag selects a value.
#ifndef WOVE_CFLAG_VALUE
#define WOVE_CFLAG_VALUE 7
#endif

// Let ordinary Clang compilation observe the selected macro value.
static inline int flag_answer(void) {
	return WOVE_CFLAG_VALUE;
}
