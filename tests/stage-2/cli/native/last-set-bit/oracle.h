// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <strings.h>
#include <stdbool.h>
#include <stdint.h>
#include <limits.h>
#include <errno.h>

// Generate native int operands independently of Wove argument/result conversion.
static inline int32_t bit_int_value(int32_t index) {
 const int values[] = {0, 1, 2, 3, 7, 8, INT_MAX, INT_MIN, -1, INT_MAX / 2 + 2};
 return values[index];
}

// Include native long values whose high bits cannot survive narrowing to int.
static inline long bit_long_value(int32_t index) {
 const long values[] = {0L, 1L, 2L, 3L, 7L, 8L, LONG_MAX, LONG_MIN, -1L, LONG_MAX / 2 + 2L};
 return values[index];
}

// Establish the same initial errno for the observed and independent native calls.
static inline void bit_prepare(void) { errno = EDOM; }

#if defined(WOVE_TEST_LAST_INT)
// Compare the scalar result and errno with the original native int operand.
static inline bool bit_observe(int32_t index, int32_t observed) {
 const int observed_errno = errno;
 errno = EDOM;
 const int expected = fls(bit_int_value(index));
 return observed == expected && observed_errno == errno;
}
#elif defined(WOVE_TEST_LAST_LONG)
// Reconstruct full-width input directly in C so symmetric Wove narrowing cannot pass.
static inline bool bit_observe(int32_t index, int32_t observed) {
 const int observed_errno = errno;
 errno = EDOM;
 const int expected = flsl(bit_long_value(index));
 return observed == expected && observed_errno == errno;
}
#endif
