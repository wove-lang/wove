// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <pthread.h>
#include <errno.h>
#include <stdbool.h>

// Compare the native hint without interpreting it as an actual peer count.
static inline bool fixture_hint(int actual) { return actual == pthread_getconcurrency(); }

// Make the native errno observation independent from previous successful calls.
static inline void fixture_seed(void) { errno = 317; }

// Repeat the same process-local hint request and compare raw status and errno with C.
static inline bool fixture_hint_status(int level, int actual) {
	int actual_errno = errno;
	errno = 317;
	int expected = pthread_setconcurrency(level);
	int expected_errno = errno;
	errno = actual_errno;
	return actual == expected && actual_errno == expected_errno;
}
