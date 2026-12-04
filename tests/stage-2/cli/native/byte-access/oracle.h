// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_BYTE_ACCESS_ORACLE_H
#define WOVE_BYTE_ACCESS_ORACLE_H
#include "user.h"
#include <stdbool.h>
#include <stdint.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
typedef struct byte_context { int observations; } byte_context;
static int byte_live, byte_drops, byte_phase, byte_errors;
static ssize_t byte_expected_count;
static uintptr_t byte_input_address, byte_output_address;
static void (*volatile byte_native_swab)(const void *, void *, ssize_t) = swab;
// Release only this fixture's owner and count exactly one destruction per scope.
static inline void bytes_drop(byte_context *context) {
 if (context == NULL) return;
 --byte_live;
 ++byte_drops;
 free(context);
}
// Give the Wove scope one native allocation with an ordinary owned lifetime.
static inline byte_context *bytes_new(void) {
 byte_context *context = calloc(1, sizeof(*context));
 if (context != NULL) ++byte_live;
 return context;
}
// Initialize all live output bytes, including the guard beyond the access bound.
static inline void bytes_fill(void *output, size_t capacity) { memset(output, 0x5a, capacity); }
// Supply a native-width negative extreme without narrowing through Wove i32.
static inline ssize_t bytes_min_count(void) { return -SSIZE_MAX - 1; }
// Supply a large positive native count that cannot fit a Wove view.
static inline ssize_t bytes_max_count(void) { return SSIZE_MAX; }
// Begin a fresh argument-evaluation observation without borrowing the live owner.
static inline int bytes_ticket(void) {
 if (byte_phase != 0 && byte_phase != 3) ++byte_errors;
 byte_phase = 1;
 return 17;
}
// Observe the second scalar argument exactly once and keep its signed native value.
static inline ssize_t bytes_count(ssize_t count) {
 if (byte_phase != 1) ++byte_errors;
 byte_phase = 2;
 byte_expected_count = count;
 return count;
}
// Remember only numeric addresses, without retaining a dereferenceable loan.
static inline void bytes_remember(const void *input, const void *output, size_t input_size, size_t output_size) {
 (void)input_size;
 (void)output_size;
 byte_input_address = (uintptr_t)input;
 byte_output_address = (uintptr_t)output;
}
// Record native entry even for nonpositive counts and copy only the promised access extent.
static inline void bytes_forward(byte_context *context, int ticket, const void *input, void *output, ssize_t count) {
 if (byte_phase != 2 || ticket != 17 || count != byte_expected_count || input == NULL || output == NULL || (uintptr_t)input != byte_input_address || (uintptr_t)output != byte_output_address) ++byte_errors;
 byte_phase = 3;
 ++context->observations;
 if (count > 0) memcpy(output, input, (size_t)count);
}
// Exercise the built-in signed count path as well as native-width counts.
static inline int bytes_builtin(const void *input, int count) {
 return count <= 0 ? count : ((const unsigned char *)input)[count - 1];
}
// A separately declared strict bridge retains the ordinary negative-count rejection.
static inline void bytes_strict(const void *input, void *output, ssize_t count) {
 if (count > 0) memcpy(output, input, (size_t)count);
}
// Compare only complete swab pairs; the unmatched odd byte is deliberately unread.
static inline bool bytes_swab_matches(const void *input, const void *output, size_t input_size, size_t output_size, ssize_t count) {
 unsigned char expected[9];
 const unsigned char *actual = output;
 if (input_size != 8 || output_size != 9) return false;
 memset(expected, 0x5a, sizeof(expected));
 byte_native_swab(input, expected, count);
 size_t accessed = count > 0 ? (size_t)count : 0;
 size_t paired = accessed & ~(size_t)1;
 if (memcmp(actual, expected, paired) != 0) return false;
 for (size_t i = accessed; i < output_size; ++i) if (actual[i] != 0x5a) return false;
 return true;
}
// Check the generic callee's full positive copy or unchanged nonpositive destination and suffix guard.
static inline bool bytes_forward_matches(byte_context *context, const void *input, const void *output, size_t input_size, size_t output_size, ssize_t count) {
 const unsigned char *actual = output;
 if (input_size != 8 || output_size != 9 || context->observations != 1 || byte_phase != 3 || byte_errors != 0) return false;
 size_t accessed = count > 0 ? (size_t)count : 0;
 if (memcmp(input, actual, accessed) != 0) return false;
 for (size_t i = accessed; i < output_size; ++i) if (actual[i] != 0x5a) return false;
 return true;
}
// Scope exit must release every context without leaking or destroying one twice.
static inline bool bytes_clean(int drops) { return byte_live == 0 && byte_drops == drops && byte_errors == 0; }
#endif
