// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <sched.h>
#include <time.h>
#include <errno.h>
#include <stdbool.h>

// Compare the current native priority without changing the calling thread's policy.
static inline bool fixture_parameters(const struct sched_param *actual, int status) {
	struct sched_param expected = {0};
	int reference = sched_getparam(0, &expected);
	return status == reference && (status != 0 || actual->sched_priority == expected.sched_priority);
}

// Compare the current native interval through the same complete timespec representation.
static inline bool fixture_interval(const struct timespec *actual, int status) {
	struct timespec expected = {0};
	int reference = sched_rr_get_interval(0, &expected);
	return status == reference && (status != 0 || (actual->tv_sec == expected.tv_sec && actual->tv_nsec == expected.tv_nsec));
}

// Seed errno immediately before each native error observation.
static inline void fixture_seed(void) { errno = 317; }

// Repeat an invalid-pid request in C; setters can never select a real process.
static inline bool fixture_invalid(int operation, int status) {
	int actual_errno = errno;
	struct sched_param parameters = {0};
	struct timespec interval = {0};
	errno = 317;
	int reference;
	// Each branch calls the same native entry point as its Wove observation.
	if (operation == 0) reference = sched_getparam(-1, &parameters);
	else if (operation == 1) reference = sched_setparam(-1, &parameters);
	else if (operation == 2) reference = sched_setscheduler(-1, SCHED_OTHER, &parameters);
	else reference = sched_rr_get_interval(-1, &interval);
	int expected_errno = errno;
	errno = actual_errno;
	return status == reference && actual_errno == expected_errno;
}
