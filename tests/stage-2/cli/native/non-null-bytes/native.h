// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_NON_NULL_BYTES_H
#define WOVE_NON_NULL_BYTES_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
// Compare the actual original pointers; a zero extent still requires presence.
static inline bool nn_identity(const void *input, const void *other, size_t count) {
 (void)count;
 return input != NULL && input == other;
}
// Observe one evaluation of the original count before bounds and pointer checks.
static inline size_t nn_count(void) { fputs("captured\n", stdout); return 0; }
// Keep an explicitly unannotated custom NULL-plus-zero API legal.
static inline bool nn_null(const void *input, size_t count) {
 return input == NULL && count == 0;
}
// A positive call proves the mutable typed byte argument is still writable.
static inline bool nn_mut(uint8_t *input, size_t count) {
 if (count != 0) input[0] = 42;
 return input != NULL;
}
enum { NN_ZERO = 0 };
// Observe backing after the named native bound has been resolved.
static inline bool nn_named(const uint8_t *input) { return input != NULL; }
// Keep the existing typed u8 array adaptation and backing.
static inline bool nn_array(const uint8_t *input, size_t count) {
 return input != NULL && count == 0;
}
// Preserve signed nonpositive values rather than changing them to zero for C.
static inline bool nn_signed(const void *input, int32_t count) {
 return input != NULL && count == -7;
}
// Retain both product operands and the original backing without substitution.
static inline bool nn_product(const void *input, size_t size, size_t count) {
 return input != NULL && size == 2 && count == 0;
}
// The observable entry marker must never be reached by an absent annotated view.
static inline int32_t nn_enter(const void *input, size_t count) {
 (void)input;
 (void)count;
 fputs("native-entered\n", stderr);
 return 42;
}
// Two formal bounds exercise global extent-check precedence before backing checks.
static inline int32_t nn_pair(const void *input, const void *other, size_t left, size_t right) {
 (void)input;
 (void)other;
 (void)left;
 (void)right;
 fputs("native-entered\n", stderr);
 return 42;
}
#endif
