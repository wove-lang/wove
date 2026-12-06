/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_GENERIC_NATIVE_FIXTURE_H
#define WOVE_GENERIC_NATIVE_FIXTURE_H
#include <stdbool.h>
#include <stdint.h>
typedef unsigned long NativeWord;
#define native_same(value) (value)
#define native_read_scalar(value) (*(value))
#define native_duplicate(value) ((value) + (value))
/* A fixed native function retains the existing shared scalar pointer contract. */
static inline void native_copy(short *output, const short *input) { *output = *input; }
/* A concrete native function exercises generic Wove call/result conversion. */
static inline long long native_signed(long long value) { return value; }
/* Keep the concrete unsigned-64 function ABI identical to its generic declaration. */
static inline uint64_t native_unsigned(uint64_t value) { return value; }
/* Preserve a native alias independently of Wove's primitive widths. */
static inline NativeWord word_value(void) { return 42UL; }
/* Check the native value without coercing its nominal Wove identity. */
static inline bool word_matches(NativeWord value) { return value == 42UL; }
#endif
