/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */

#include "out-library.h"

/* Each active list belongs to this caller through the exported call. */
static int invoke(int branch, ...) {
	va_list arguments;
	va_start(arguments, branch);
	int count = Print(branch, arguments);
	va_end(arguments);
	return count;
}

/* Observe each branch's original argument and native byte count. */
int main(void) {
	return invoke(0, 4) == 1 && invoke(1, 2) == 2 ? 42 : 1;
}
