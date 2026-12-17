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
	int number = 0;
	if (invoke(0, 4) != 1 || invoke(1, 2) != 2) return 1;
	if (invoke(2, 42) != 2) return 2;
	if (invoke(3, &number) != 1 || number != 42) return 3;
	if (invoke(4, 42) != 2) return 4;
	return 42;
}
