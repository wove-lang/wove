/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */

#ifndef WOVE_NATIVE_FUNCTION_REFERENCE_FIXTURE_H
#define WOVE_NATIVE_FUNCTION_REFERENCE_FIXTURE_H

#include <stdint.h>

#define native_reference_macro(value) (value)

/* Keep an address whose identity belongs to this translation unit. */
static inline int32_t native_reference_step(int32_t value) {
	return value;
}

/* Check the actual callback address before invoking the existing scalar ABI. */
static inline int32_t native_reference_accept(int32_t (*callback)(int32_t)) {
	if (callback != native_reference_step) return -1;
	return callback(42);
}

/* Preserve an explicit variadic native contract on direct calls. */
static inline int32_t native_reference_variadic(int32_t first, ...) {
	return first;
}

/* Give the direct snapshot adapter immutable native text to copy. */
static inline const char *native_reference_text(void) {
	return "reference";
}

/* Observe the converted argument through the ordinary native pointer ABI. */
static inline int32_t native_reference_string(const char *text) {
	return text[0] == 'r' ? 42 : -1;
}

#endif
