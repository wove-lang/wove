// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef STANDARD_STREAMS_ORACLE_H
#define STANDARD_STREAMS_ORACLE_H
#include <errno.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

static uint32_t fixture_trace;
struct fixture_probe { FILE *stream; int32_t acquired; };

// Attempt acquisition without blocking the owner that joins this worker.
static void *fixture_try_worker(void *argument) {
	struct fixture_probe *probe = argument;
	probe->acquired = ftrylockfile(probe->stream) == 0;
	// Release only an acquisition owned by this thread.
	if (probe->acquired) { funlockfile(probe->stream); }
	return NULL;
}

// Observe the selected runtime stream and join before the stack probe expires.
static inline int32_t fixture_other_lock(int32_t output) {
	struct fixture_probe probe = {output ? stdout : stdin, -1};
	pthread_t thread;
	// No thread or lock exists after a failed creation.
	if (pthread_create(&thread, NULL, fixture_try_worker, &probe) != 0) { return -1; }
	// The valid default-joinable worker must finish before this call returns.
	if (pthread_join(thread, NULL) != 0) { abort(); }
	return probe.acquired;
}

// Give the independent native EOF calls the same incoming errno.
static inline void fixture_prepare_errno(void) { errno = EDOM; }

// Capture errno immediately after the observed Wove call.
static inline int32_t fixture_errno(void) { return errno; }

// Observe input indicators without clearing or advancing the stream.
static inline uint32_t fixture_input_state(void) {
	return (feof(stdin) ? 1u : 0u) | (ferror(stdin) ? 2u : 0u);
}

// Compare the native EOF path while the same thread still owns the input lock.
static inline bool fixture_eof_matches(int32_t value, int32_t observed_errno, uint32_t state) {
	int saved = errno;
	errno = EDOM;
	int expected = getchar();
	int expected_errno = errno;
	uint32_t expected_state = fixture_input_state();
	errno = saved;
	return value == expected && expected == EOF && observed_errno == expected_errno
		&& state == expected_state && (state & 1u) != 0 && (state & 2u) == 0;
}

// Reset observations before one macro invocation.
static inline void fixture_reset_trace(void) { fixture_trace = 0; }

// Record evaluation of an ordinary Wove character argument.
static inline void fixture_character_effect(void) { ++fixture_trace; }

// Observe whether the argument was evaluated once.
static inline uint32_t fixture_effects(void) { return fixture_trace; }

// Keep the native unsigned-byte conversion independent of EOF.
static inline int32_t fixture_byte(int32_t value) { return (unsigned char)value; }

// Check the early-work path left input unread after all explicit locks were released.
static inline int32_t fixture_input_first(void) { return getchar(); }
#endif
