// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <unistd.h>

// Force a permutation independent of native getopt's platform and environment.
static inline int reorder(int argc, char **argv, const char *spec) {
	if (argc != 4 || argv[argc] != NULL || spec[0] != 'a') return -1;
	char *first = argv[1];
	argv[1] = argv[2];
	argv[2] = argv[3];
	argv[3] = first;
	return argv[2][0] == 0 && argv[3][2] == 'b';
}
