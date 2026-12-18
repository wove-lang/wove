// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <stdlib.h>

typedef struct { unsigned char *data; } sink;

// Report the alignment used by this test device.
static inline int granule(void) { return 8; }

// Allocate writable backing without modifying the output on failure.
static inline int claim(void **output, size_t alignment, size_t size) {
	if (alignment != (size_t)granule()) return 1;
	void *p = malloc(size);
	if (!p) return 2;
	*output = p;
	return 0;
}

// A fresh receiver starts with no reserved storage.
static inline int prepare(sink *item) {
	item->data = NULL;
	return 0;
}

// Keep the pointer only after accepting the native size.
static inline int attach(sink *item, void *data, size_t size) {
	if (size < 16) return 7;
	item->data = data;
	item->data[0] = 42;
	return 0;
}

// Observe the retained byte before releasing the association.
static inline int finish(sink *item) {
	if (item->data && item->data[0] != 42) return 1;
	item->data = NULL;
	return 0;
}
