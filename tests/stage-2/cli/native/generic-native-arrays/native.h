/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_GENERIC_ARRAY_FIXTURE_H
#define WOVE_GENERIC_ARRAY_FIXTURE_H
#include <stdbool.h>
void fixture_drop(void *value);
typedef double Real;
typedef struct { int value; } Pair;
/* Both operations are genuinely polymorphic typed pointer expressions. */
#define fixture_copy(output, input) ((output)[0] = (input)[0], 42)
#define fixture_same(left, right) ((left) == (right))
#define fixture_real() 42.5
#define fixture_real_matches(value) ((value) == 42.5)
/* Construct a real complete native record for the array value oracle. */
static inline Pair fixture_pair(int value) { return (Pair){value}; }
/* Clang must reject specializing this native record operation with a scalar. */
#define fixture_record(input) ((input)[0].value)
/* Read through the actual native float pointer ABI. */
static inline float fixture_float_read(const float *input) { return input[0]; }
/* Write one actual native double without touching the caller's suffix. */
static inline void fixture_double_write(double *output) { output[0] = 42.5; }
#endif
