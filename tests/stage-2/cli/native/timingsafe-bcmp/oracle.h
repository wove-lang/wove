// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <string.h>
#include <stdbool.h>
#include <errno.h>
static int expected_result;
static int expected_errno;
// Observe the actual native integer result and errno independently of Wove result transport.
static inline void comparison_prepare(const unsigned char *left, const unsigned char *right, size_t count) {
 errno = EDOM;
 expected_result = timingsafe_bcmp(left, right, count);
 expected_errno = errno;
 errno = EDOM;
}
// Check ordinary native result observations without making a timing measurement.
static inline bool comparison_observe(int observed) { return observed == expected_result && errno == expected_errno; }
