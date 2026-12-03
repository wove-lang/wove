// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <sys/time.h>
#include <time.h>
#include <stdbool.h>

// Compare all normalized output fields with an independent native addition.
static inline bool fixture_sum(const struct timeval *left, const struct timeval *right, const struct timeval *output) {
	struct timeval expected;
	timeradd(left, right, &expected);
	return output->tv_sec == expected.tv_sec && output->tv_usec == expected.tv_usec;
}

// Preserve the native subtraction's negative-second and microsecond borrow behavior.
static inline bool fixture_difference(const struct timeval *left, const struct timeval *right, const struct timeval *output) {
	struct timeval expected;
	timersub(left, right, &expected);
	return output->tv_sec == expected.tv_sec && output->tv_usec == expected.tv_usec;
}

// Check the selected header's conversion through the canonical native timespec fields.
static inline bool fixture_conversion(const struct timeval *input, const struct timespec *output) {
	struct timespec expected;
	TIMEVAL_TO_TIMESPEC(input, &expected);
	return output->tv_sec == expected.tv_sec && output->tv_nsec == expected.tv_nsec;
}

// Compare truncation, including negative nanoseconds, using the native timeval-first macro order.
static inline bool fixture_truncation(const struct timespec *input, const struct timeval *output) {
	struct timeval expected;
	TIMESPEC_TO_TIMEVAL(&expected, input);
	return output->tv_sec == expected.tv_sec && output->tv_usec == expected.tv_usec;
}
