// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <pthread.h>
#include <time.h>
#include <errno.h>
#include <stdbool.h>

// Give Wove and the independent native operation the same initial errno state.
static inline void cpu_clock_prepare(void) { errno = 317; }

// Compare status and the native clock identity while this current-thread identifier remains live.
static inline bool cpu_clock_matches(pthread_t thread, clockid_t clock, int status, int error) {
	clockid_t expected;
	errno = 317;
	int expected_status = pthread_getcpuclockid(thread, &expected);
	int expected_error = errno;
	// Never read the native output on an error; its positive status remains an error number.
	return status == expected_status && error == expected_error && (status != 0 || clock == expected);
}

// Check the returned identifier through an existing clock query without any elapsed-time threshold.
static inline bool cpu_clock_resolution(clockid_t clock, const struct timespec *observed, int status) {
	struct timespec expected;
	int expected_status = clock_getres(clock, &expected);
	// Failed resolution queries do not promise initialized record fields.
	if (status != expected_status || status != 0) {
		return false;
	}
	return observed->tv_sec == expected.tv_sec && observed->tv_nsec == expected.tv_nsec;
}
