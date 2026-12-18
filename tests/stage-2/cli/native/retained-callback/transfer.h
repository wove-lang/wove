// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stddef.h>

struct operations {
	size_t (*fill_size)(size_t, unsigned char *);
	int (*fill)(size_t, unsigned char *, int);
	int (*inspect)(const unsigned char *, size_t);
};

// Keep the output uninitialized until the receiver writes it. Observe only completed bytes.
static inline int transfer(struct operations ops, int mode) {
	unsigned char bytes[2];
	if (mode == 0) {
		if (ops.fill_size(sizeof bytes, bytes) != 1 || bytes[0] != 17) return -1;
	}
	int count = ops.fill(mode == 5 ? 0 : sizeof bytes, bytes, mode);
	if (count <= 0) return count;
	return ops.inspect(bytes, mode == 4 ? 0 : (size_t)count);
}
