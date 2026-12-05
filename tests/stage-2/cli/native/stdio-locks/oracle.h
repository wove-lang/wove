// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef STDIO_LOCKS_ORACLE_H
#define STDIO_LOCKS_ORACLE_H
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

static int fixture_descriptor = -1;
static uint32_t fixture_trace;

struct fixture_probe { FILE *stream; int32_t acquired; };

// Attempt from a distinct thread without blocking the owner that joins us.
static void *fixture_try_worker(void *argument) {
	struct fixture_probe *probe = argument;
	probe->acquired = ftrylockfile(probe->stream) == 0;
	// Release only an acquisition owned by this worker.
	if (probe->acquired) { funlockfile(probe->stream); }
	return NULL;
}

// Join before returning so no native thread retains the borrowed File pointer.
static inline int32_t fixture_other_lock(FILE *stream) {
	struct fixture_probe probe = {stream, -1};
	pthread_t thread;
	// A failed creation has acquired neither a thread nor a stream lock.
	if (pthread_create(&thread, NULL, fixture_try_worker, &probe) != 0) { return -1; }
	// Valid default-joinable threads must finish before the borrowed pointer can expire.
	if (pthread_join(thread, NULL) != 0) { abort(); }
	return probe.acquired;
}

// Remember a descriptor value without retaining the caller's File pointer.
static inline void fixture_remember(FILE *stream) { fixture_descriptor = fileno(stream); }

// Observe lexical File cleanup before any subsequent allocation could reuse the descriptor.
static inline bool fixture_closed(void) {
	int saved = errno;
	errno = 0;
	int result = fcntl(fixture_descriptor, F_GETFD);
	bool closed = fixture_descriptor >= 0 && result == -1 && errno == EBADF;
	errno = saved;
	return closed;
}

// Reset observations before one native macro/function invocation.
static inline void fixture_reset_trace(void) { fixture_trace = 0; }

// Record evaluation of the first ordinary Wove argument.
static inline void fixture_character_effect(void) { fixture_trace = fixture_trace * 10 + 1; }

// Record a borrowed stream expression without returning a native alias.
static inline void fixture_stream_effect(void) { fixture_trace = fixture_trace * 10 + 2; }

// Distinguish single source-order evaluation from a macro re-evaluating its stream operand.
static inline uint32_t fixture_effects(void) { return fixture_trace; }

// Compare the native unsigned-byte conversion without assuming EOF has that value.
static inline int32_t fixture_byte(int32_t value) { return (unsigned char)value; }

// Capture the original stream indicators without changing them.
static inline uint32_t fixture_state(FILE *stream) { return (feof(stream) ? 1u : 0u) | (ferror(stream) ? 2u : 0u); }

// Give the Wove and native EOF calls the same incoming errno.
static inline void fixture_prepare_errno(void) { errno = EDOM; }

// Capture errno immediately after the observed native operation.
static inline int32_t fixture_errno(void) { return errno; }

// Observe native EOF, stream flags and errno on an independent valid empty stream.
static inline bool fixture_eof_matches(int32_t value, int32_t observed_errno, uint32_t state) {
	int saved = errno;
	FILE *stream = tmpfile();
	// Failure leaves no owned oracle stream to release.
	if (!stream) { errno = saved; return false; }
	flockfile(stream);
	errno = EDOM;
	int expected = getc_unlocked(stream);
	int expected_errno = errno;
	uint32_t expected_state = fixture_state(stream);
	funlockfile(stream);
	int closed = fclose(stream);
	errno = saved;
	return closed == 0 && value == expected && observed_errno == expected_errno && state == expected_state;
}
#endif
