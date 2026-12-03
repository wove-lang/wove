// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_TEST_TERMIOS_SETTINGS_ORACLE_H
#define WOVE_TEST_TERMIOS_SETTINGS_ORACLE_H

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <util.h>
#else
#include <pty.h>
#endif

#if (defined(__APPLE__) && (!defined(_POSIX_C_SOURCE) || defined(_DARWIN_C_SOURCE))) || defined(__USE_MISC)
#define FIXTURE_TERMIOS_EXTENSIONS 1
#else
#define FIXTURE_TERMIOS_EXTENSIONS 0
#endif

typedef struct fixture_settings_context {
	int fd[2][3];
	bool saved[2];
	struct termios initial[2];
	struct termios baseline[2];
	struct termios expected;
	bool expected_valid;
} fixture_settings_context;

static int fixture_live_count;
static int fixture_drop_count;
static int fixture_restore_count;
static int fixture_bad_cleanup_count;
static int fixture_field_write_count;

// Compare defined fields and native logical speeds, never padding or a guessed baud representation.
static inline bool fixture_same(const struct termios *a, const struct termios *b) {
	if (a->c_iflag != b->c_iflag || a->c_oflag != b->c_oflag
		|| a->c_cflag != b->c_cflag || a->c_lflag != b->c_lflag
		|| cfgetispeed(a) != cfgetispeed(b) || cfgetospeed(a) != cfgetospeed(b)
		|| memcmp(a->c_cc, b->c_cc, sizeof a->c_cc) != 0) return false;
#if defined(__linux__)
	if (a->c_line != b->c_line) return false;
#endif
	return true;
}

// Restore each private terminal and discard test input; flushing avoids a native pending-input state on canonical restoration.
static inline void fixture_drop(fixture_settings_context *context) {
	if (!context) return;
	for (int side = 0; side < 2; ++side) {
		int *fd = context->fd[side];
		if (context->saved[side]) {
			struct termios restored = {0};
			if (tcsetattr(fd[1], TCSAFLUSH, &context->initial[side]) != 0
				|| tcgetattr(fd[1], &restored) != 0
				|| !fixture_same(&restored, &context->initial[side])) ++fixture_bad_cleanup_count;
			++fixture_restore_count;
		}
		for (int index = 0; index < 3; ++index) {
			if (fd[index] < 0) continue;
			int owned = fd[index];
			if (close(owned) != 0) ++fixture_bad_cleanup_count;
			errno = 0;
			if (fcntl(owned, F_GETFD) != -1 || errno != EBADF) ++fixture_bad_cleanup_count;
		}
	}
	--fixture_live_count;
	++fixture_drop_count;
	free(context);
}

// Prepare paired terminals from native settings, preserving the original state for every cleanup path.
static inline fixture_settings_context *fixture_new(int fail_after_first, bool cooked) {
	fixture_settings_context *context = calloc(1, sizeof *context);
	if (!context) return NULL;
	++fixture_live_count;
	for (int side = 0; side < 2; ++side)
		for (int index = 0; index < 3; ++index) context->fd[side][index] = -1;
	for (int side = 0; side < 2; ++side) {
		int *fd = context->fd[side];
		if (openpty(&fd[0], &fd[1], NULL, NULL, NULL) != 0
			|| tcgetattr(fd[1], &context->initial[side]) != 0) { fixture_drop(context); return NULL; }
		context->saved[side] = true;
		struct termios settings = context->initial[side];
		settings.c_cc[VMIN] = 1;
		settings.c_cc[VTIME] = 0;
		if (cooked) {
			settings.c_iflag |= IGNBRK | ICRNL | IXON | IXOFF;
			settings.c_oflag |= OPOST;
			settings.c_lflag |= ECHO | ICANON | ISIG | IEXTEN;
		} else {
			settings.c_iflag = 0;
			settings.c_oflag = 0;
			settings.c_lflag = 0;
		}
		if (tcsetattr(fd[1], TCSANOW, &settings) != 0
			|| tcgetattr(fd[1], &context->baseline[side]) != 0) { fixture_drop(context); return NULL; }
		if (!side && fail_after_first) { fixture_drop(context); return NULL; }
		for (int index = 0; index < 2; ++index) {
			int flags = fcntl(fd[index], F_GETFL);
			if (flags < 0 || fcntl(fd[index], F_SETFL, flags | O_NONBLOCK) != 0) { fixture_drop(context); return NULL; }
		}
		fd[2] = open("/dev/null", O_RDWR);
		if (fd[2] < 0) { fixture_drop(context); return NULL; }
	}
	context->expected = context->baseline[1];
	context->expected_valid = true;
	return context;
}

// Select only this context's terminal, non-terminal or intentionally invalid descriptor.
static inline int fixture_fd(fixture_settings_context *context, int kind) {
	return kind < 0 ? -1 : context->fd[0][kind ? 2 : 1];
}

// Check the selected header's own symbolic values under the exact declared aliases.
static inline bool fixture_constants(speed_t zero, speed_t baud, int now, int drain, int flush) {
	return zero == B0 && baud == B9600 && now == TCSANOW && drain == TCSADRAIN && flush == TCSAFLUSH;
}

// Pass a nominal native character value through its real scalar C argument and result.
static inline cc_t fixture_cc(cc_t value) { return value; }

// Observe the active header's native extent independently of the Wove field declaration.
static inline int fixture_cc_count(void) { return NCCS; }

// Compare one typed Wove read with the independent initialized native record.
static inline bool fixture_cc_value(fixture_settings_context *context, int index, cc_t actual) {
	return context->expected_valid && index >= 0 && index < NCCS && actual == context->expected.c_cc[index];
}

// Change only the reference record; Wove must perform its own indexed write to match it.
static inline cc_t fixture_cc_next(fixture_settings_context *context, int index) {
	context->expected.c_cc[index] ^= (cc_t)1;
	return context->expected.c_cc[index];
}

// Supply an exact full-width Speed for native acceptance/rejection comparisons without applying it to a terminal.
static inline speed_t fixture_bad_speed(void) { return (speed_t)~(speed_t)0; }

// Establish expected output only after native success; failed output storage is never read as settings.
static inline bool fixture_get_status(fixture_settings_context *context, int kind, int actual, int saved_errno) {
	int fd = kind < 0 ? -1 : context->fd[1][kind ? 2 : 1];
	struct termios output = {0};
	errno = ERANGE;
	int expected = tcgetattr(fd, &output);
	int native_errno = errno;
	if (expected == 0) { context->expected = output; context->expected_valid = true; }
	bool valid = actual == expected && saved_errno == native_errno;
	if (!valid) fprintf(stderr, "tcgetattr kind=%d Wove=%d/%d native=%d/%d\n", kind, actual, saved_errno, expected, native_errno);
	return valid && (kind ? expected == -1 : expected == 0);
}

// Change only the independent expected flags; Wove performs the actual local or reference field write.
static inline tcflag_t fixture_flag_next(fixture_settings_context *context, tcflag_t actual) {
	++fixture_field_write_count;
	context->expected.c_lflag = actual ^ ECHO;
	return context->expected.c_lflag;
}

// Check each native RHS was evaluated once for its corresponding Wove store.
static inline bool fixture_flag_calls(int expected) { return fixture_field_write_count == expected; }

// Read the Wove object only after its successful acquisition or a checked native mutation of that valid object.
static inline bool fixture_record(fixture_settings_context *context, const struct termios *actual) {
	return context->expected_valid && fixture_same(actual, &context->expected);
}

// Ensure Wove's saved value preserved hidden control characters as well as exposed fields.
static inline bool fixture_saved(fixture_settings_context *context, const struct termios *actual) {
	return fixture_same(actual, &context->baseline[0]);
}

// Verify each exposed member independently under its exact native alias, including raw speed storage.
static inline bool fixture_fields(fixture_settings_context *context,
		tcflag_t input, tcflag_t output, tcflag_t control, tcflag_t local,
		speed_t input_speed, speed_t output_speed) {
	const struct termios *expected = &context->expected;
	return context->expected_valid && input == expected->c_iflag && output == expected->c_oflag
		&& control == expected->c_cflag && local == expected->c_lflag
		&& input_speed == expected->c_ispeed && output_speed == expected->c_ospeed;
}

// Reset only the independent expected record before Wove restores its own saved copy.
static inline void fixture_use_saved(fixture_settings_context *context) {
	context->expected = context->baseline[1];
	context->expected_valid = true;
}

// Compare a native getter and its untouched errno without assuming raw speed fields contain its result.
static inline bool fixture_speed_read(fixture_settings_context *context, int which, speed_t actual, int saved_errno) {
	if (!context->expected_valid) return false;
	errno = ERANGE;
	speed_t expected = which ? cfgetospeed(&context->expected) : cfgetispeed(&context->expected);
	int native_errno = errno;
	return actual == expected && saved_errno == native_errno;
}

// Apply the same local-record speed mutation natively, preserving deferred errors and native input-zero semantics.
static inline bool fixture_speed_status(fixture_settings_context *context, int which,
		speed_t speed, int actual, int saved_errno) {
	if (!context->expected_valid) return false;
	errno = ERANGE;
	int expected;
	switch (which) {
	case 0: expected = cfsetispeed(&context->expected, speed); break;
	case 1: expected = cfsetospeed(&context->expected, speed); break;
#if FIXTURE_TERMIOS_EXTENSIONS
	case 2: expected = cfsetspeed(&context->expected, speed); break;
#endif
	default: return false;
	}
	int native_errno = errno;
	bool valid = actual == expected && saved_errno == native_errno;
	if (!valid) fprintf(stderr, "speed setter=%d Wove=%d/%d native=%d/%d\n", which, actual, saved_errno, expected, native_errno);
	return valid;
}

// Apply independent expected settings to the reference terminal and compare only the raw native outcome.
static inline bool fixture_apply_status(fixture_settings_context *context, int kind,
		int action, int actual, int saved_errno) {
	if (!context->expected_valid) return false;
	int fd = kind < 0 ? -1 : context->fd[1][kind ? 2 : 1];
	errno = ERANGE;
	int expected = tcsetattr(fd, action, &context->expected);
	int native_errno = errno;
	bool valid = actual == expected && saved_errno == native_errno;
	if (!valid) fprintf(stderr, "tcsetattr kind=%d action=%d Wove=%d/%d native=%d/%d\n", kind, action, actual, saved_errno, expected, native_errno);
	bool successful = kind == 0 && (action == TCSANOW || action == TCSADRAIN || action == TCSAFLUSH);
	return valid && (successful ? expected == 0 : expected == -1);
}

#if FIXTURE_TERMIOS_EXTENSIONS
// Compare the native raw transformation rather than imposing a shared Darwin/glibc flag mask.
static inline bool fixture_raw(fixture_settings_context *context, const struct termios *actual, int saved_errno) {
	if (!context->expected_valid) return false;
	errno = ERANGE;
	cfmakeraw(&context->expected);
	int native_errno = errno;
	return saved_errno == native_errno && fixture_same(actual, &context->expected);
}
#endif

// Consume one already transmitted output byte before selecting a draining attribute action.
static inline bool fixture_drain_ready(fixture_settings_context *context) {
	for (int side = 0; side < 2; ++side) {
		int *fd = context->fd[side];
		unsigned char byte = 0;
		struct pollfd ready = { .fd = fd[0], .events = POLLIN };
		if (write(fd[1], "D", 1) != 1 || poll(&ready, 1, 1000) != 1
			|| read(fd[0], &byte, 1) != 1 || byte != 'D') return false;
	}
	return true;
}

// Make a bounded input byte readable on the private raw terminal before the flushing attribute action.
static inline bool fixture_input_ready(fixture_settings_context *context) {
	for (int side = 0; side < 2; ++side) {
		int *fd = context->fd[side];
		struct pollfd ready = { .fd = fd[1], .events = POLLIN };
		if (write(fd[0], "I", 1) != 1 || poll(&ready, 1, 1000) != 1 || !(ready.revents & POLLIN)) return false;
	}
	return true;
}

// Require the unread input to have been discarded by the successful private-terminal flush.
static inline bool fixture_input_empty(fixture_settings_context *context) {
	for (int side = 0; side < 2; ++side) {
		unsigned char byte;
		errno = 0;
		if (read(context->fd[side][1], &byte, 1) != -1 || (errno != EAGAIN && errno != EWOULDBLOCK)) return false;
	}
	return true;
}

// Account for native allocations, terminal restoration and each closed descriptor on every exit path.
static inline bool fixture_clean(int drops, int restores) {
	return fixture_live_count == 0 && fixture_drop_count == drops
		&& fixture_restore_count == restores && fixture_bad_cleanup_count == 0;
}

#endif
