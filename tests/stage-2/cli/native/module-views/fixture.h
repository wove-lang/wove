/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_TEST_MODULE_VIEWS_H
#define WOVE_TEST_MODULE_VIEWS_H
#include <stdint.h>
typedef uint16_t fixture_word;
/* Compare live simultaneous loans without retaining a pointer beyond the call. */
static inline int32_t fixture_same_storage(const uint32_t *first, const uint32_t *again,
		const uint32_t *other) {
	return first == again && first != other && first[0] == UINT32_C(257) &&
		first[1] == UINT32_C(65539) && first[2] == UINT32_C(2147483648) ? 42 : 1;
}
#endif
