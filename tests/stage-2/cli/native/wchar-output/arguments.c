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

/* Verify element count and the caller-owned scan destination. */
int main(void) {
	int number = 0;
	if (invoke(0, 42) != 2) return 1;
	return invoke(1, &number) == 1 && number == 42 ? 42 : 2;
}
