// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <sys/time.h>
#include <stdbool.h>
#include <stddef.h>
#include <errno.h>

// Check every interval/value field after Wove disarms its private process timer.
static inline bool fixture_disarmed(const struct itimerval *sample) {
	return sample->it_interval.tv_sec == 0 && sample->it_interval.tv_usec == 0 &&
		sample->it_value.tv_sec == 0 && sample->it_value.tv_usec == 0;
}

// Seed the native error slot before the invalid-selector control.
static inline void fixture_seed(void) { errno = 317; }

// Compare the null-previous-setting error with the same invalid native request.
static inline bool fixture_invalid(int actual) {
	int actual_errno = errno;
	struct itimerval setting = {0};
	errno = 317;
	int expected = setitimer(-1, &setting, NULL);
	int expected_errno = errno;
	errno = actual_errno;
	return actual == expected && actual_errno == expected_errno;
}
