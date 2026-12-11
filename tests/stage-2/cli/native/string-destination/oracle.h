// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_TEST_STRING_DESTINATION_H
#define WOVE_TEST_STRING_DESTINATION_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
static const unsigned char *original;
// Record an original buffer address before its exclusive native call.
static inline void remember(const unsigned char *buffer, size_t count) {
 (void)count;
 original = buffer;
}
// Observe only opaque pointer identity; do not grant Wove pointer access or position.
static inline bool same_pointer(void *result) { return result == original; }
// Supply a native-width count that cannot fit a Wove view.
static inline size_t huge_count(void) { return SIZE_MAX; }
#endif
