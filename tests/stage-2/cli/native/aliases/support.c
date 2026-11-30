/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include "support.h"
#ifdef ALIAS_STALE
#error "inherited and earlier definitions must have been cleared"
#endif

/* Read the forwarded compiler definition after both list resets. */
int32_t alias_answer(void) {
	return ALIAS_VALUE;
}
