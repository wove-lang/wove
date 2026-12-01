/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_TEST_INLINE_FLOAT_SCALAR_H
#define WOVE_TEST_INLINE_FLOAT_SCALAR_H
#include <stdbool.h>
typedef float fixture_float;
typedef double fixture_double;
typedef long double fixture_eval;
typedef struct {
	fixture_float single[2];
	fixture_double wide[2];
	fixture_eval extended[2];
} FixtureFloatRecord;
/* Supply exact native values without extending Wove's existing opaque scalar operations. */
static inline fixture_float fixture_single(void) { return 1.25f; }
/* Supply an exactly representable double value. */
static inline fixture_double fixture_wide(void) { return 2.5; }
/* Supply an exactly representable long double value. */
static inline fixture_eval fixture_extended(void) { return 3.75L; }
/* Verify the float element through its existing native ABI. */
static inline bool fixture_matches_single(fixture_float value) { return value == 1.25f; }
/* Verify the double element through its existing native ABI. */
static inline bool fixture_matches_wide(fixture_double value) { return value == 2.5; }
/* Verify the long double element through its existing native ABI. */
static inline bool fixture_matches_extended(fixture_eval value) { return value == 3.75L; }
#endif
