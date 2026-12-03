/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */

#ifndef WOVE_TEST_NATIVE_CONTEXT_H
#define WOVE_TEST_NATIVE_CONTEXT_H
typedef unsigned long context_count;
static inline context_count context_value(void) {
	return WOVE_TEST_CONTEXT_VALUE;
}
#endif
