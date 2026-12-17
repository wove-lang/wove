// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stdlib.h>

// Supply an unusable output on failure and a real allocation on retry.
static inline int produce(char **slot, int status) {
	// A failed allocation-only writer can leave an unspecified pointer.
	if (status < 0) {
		*slot = (char *)-1;
		return status;
	}
	*slot = malloc(2);
	if (!*slot) return -1;
	(*slot)[0] = 42;
	(*slot)[1] = 0;
	return 1;
}
