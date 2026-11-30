// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_TEST_TERMIOS_ORACLE_H
#define WOVE_TEST_TERMIOS_ORACLE_H

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <termios.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <util.h>
#else
#include <pty.h>
#endif

typedef struct fixture_pty {
	int actual[3];
	int reference[3];
	int queued[2];
} fixture_pty;

static int fixture_live_count;
static int fixture_drop_count;
static int fixture_bad_close_count;

// Restore and release only this fixture's private terminals and non-terminal controls.
static inline void fixture_drop(fixture_pty *context) {
	if (!context) return;
	for (int side = 0; side < 2; ++side) {
		int *fds = side ? context->reference : context->actual;
		if (fds[1] >= 0) (void)tcflow(fds[1], TCOON);
		for (int index = 0; index < 3; ++index) {
			if (fds[index] >= 0) {
				int fd = fds[index];
				if (close(fd) != 0) ++fixture_bad_close_count;
				errno = 0;
				if (fcntl(fd, F_GETFD) != -1 || errno != EBADF) ++fixture_bad_close_count;
				fds[index] = -1;
			}
		}
	}
	--fixture_live_count;
	++fixture_drop_count;
	free(context);
}

// Acquire two equivalent noncanonical PTYs with explicit software-input flow control.
static inline fixture_pty *fixture_new(int fail_after_first) {
	fixture_pty *context = malloc(sizeof(*context));
	if (!context) return NULL;
	++fixture_live_count;
	context->queued[0] = context->queued[1] = 0;
	for (int index = 0; index < 3; ++index) context->actual[index] = context->reference[index] = -1;
	for (int side = 0; side < 2; ++side) {
		int *fds = side ? context->reference : context->actual;
		if (openpty(&fds[0], &fds[1], NULL, NULL, NULL) != 0) { fixture_drop(context); return NULL; }
		if (!side && fail_after_first) { fixture_drop(context); return NULL; }
		struct termios settings;
		if (tcgetattr(fds[1], &settings) != 0) { fixture_drop(context); return NULL; }
		settings.c_iflag = IXOFF;
		settings.c_oflag = 0;
		settings.c_lflag = 0;
		settings.c_cflag |= CREAD;
		settings.c_cc[VMIN] = 1;
		settings.c_cc[VTIME] = 0;
		settings.c_cc[VSTOP] = 19;
		settings.c_cc[VSTART] = 17;
		if (tcsetattr(fds[1], TCSANOW, &settings) != 0) { fixture_drop(context); return NULL; }
		for (int index = 0; index < 2; ++index) {
			int flags = fcntl(fds[index], F_GETFL);
			if (flags < 0 || fcntl(fds[index], F_SETFL, flags | O_NONBLOCK) != 0) {
				fixture_drop(context); return NULL;
			}
		}
		fds[2] = open("/dev/null", O_RDWR);
		if (fds[2] < 0) { fixture_drop(context); return NULL; }
	}
	return context;
}

// Expose the subject descriptor while ownership remains with the Wove-scoped context.
static inline int fixture_fd(fixture_pty *context, int kind) {
	return kind < 0 ? -1 : context->actual[kind ? 2 : 1];
}

// Compare all selectors against the actual selected header instead of a platform number table.
static inline bool fixture_selectors(int a, int b, int c, int d, int e, int f, int g) {
	return a == TCOOFF && b == TCOON && c == TCIOFF && d == TCION
		&& e == TCIFLUSH && f == TCOFLUSH && g == TCIOFLUSH;
}

// Wait only for this bounded private-PTY payload, never for a user terminal or elapsed-time measurement.
static inline bool fixture_take(int fd, unsigned char *data, size_t count) {
	size_t total = 0;
	for (size_t attempts = 0; attempts <= count && total < count; ++attempts) {
		struct pollfd ready = { .fd = fd, .events = POLLIN };
		if (poll(&ready, 1, 1000) != 1 || !(ready.revents & POLLIN)) return false;
		ssize_t observed = read(fd, data + total, count - total);
		if (observed <= 0) return false;
		total += (size_t)observed;
	}
	return total == count;
}

// Transmit and consume a bounded byte before asking drain to wait on an empty output queue.
static inline bool fixture_drain_ready(fixture_pty *context) {
	for (int side = 0; side < 2; ++side) {
		int *fds = side ? context->reference : context->actual;
		unsigned char byte = 0;
		if (write(fds[1], "D", 1) != 1 || !fixture_take(fds[0], &byte, 1) || byte != 'D') return false;
	}
	return true;
}

// A stopped PTY may accept one queued byte or reject a nonblocking write; neither may reach its peer yet.
static inline bool fixture_output_stopped(fixture_pty *context) {
	for (int side = 0; side < 2; ++side) {
		int *fds = side ? context->reference : context->actual;
		errno = 0;
		ssize_t queued = write(fds[1], "Q", 1);
		if (queued != 1 && !(queued == -1 && (errno == EAGAIN || errno == EWOULDBLOCK))) return false;
		context->queued[side] = queued == 1;
		struct pollfd ready = { .fd = fds[0], .events = POLLIN };
		if (poll(&ready, 1, 0) != 0) return false;
	}
	return context->queued[0] == context->queued[1];
}

// Consume any admitted queued byte, then prove fresh output works after the resume operation.
static inline bool fixture_output_resumed(fixture_pty *context) {
	for (int side = 0; side < 2; ++side) {
		int *fds = side ? context->reference : context->actual;
		unsigned char byte = 0;
		if (context->queued[side] && (!fixture_take(fds[0], &byte, 1) || byte != 'Q')) return false;
		context->queued[side] = 0;
		if (write(fds[1], "R", 1) != 1 || !fixture_take(fds[0], &byte, 1) || byte != 'R') return false;
	}
	return true;
}

// Check the explicitly configured STOP and START characters in native transmission order.
static inline bool fixture_flow_characters(fixture_pty *context) {
	for (int side = 0; side < 2; ++side) {
		unsigned char bytes[2];
		int *fds = side ? context->reference : context->actual;
		if (!fixture_take(fds[0], bytes, 2)) {
			fprintf(stderr, "flow-character read failed: side=%d errno=%d\n", side, errno);
			return false;
		}
		if (bytes[0] != 19 || bytes[1] != 17) {
			fprintf(stderr, "flow-character mismatch: side=%d bytes=%u,%u\n", side, bytes[0], bytes[1]);
			return false;
		}
	}
	return true;
}

// Make unread input observable without consuming it before the tested flush.
static inline bool fixture_input_ready(fixture_pty *context) {
	for (int side = 0; side < 2; ++side) {
		int *fds = side ? context->reference : context->actual;
		struct pollfd ready = { .fd = fds[1], .events = POLLIN };
		if (write(fds[0], "I", 1) != 1 || poll(&ready, 1, 1000) != 1 || !(ready.revents & POLLIN)) return false;
	}
	return true;
}

// A successful input flush must remove the queued byte from both independent raw terminals.
static inline bool fixture_input_empty(fixture_pty *context) {
	for (int side = 0; side < 2; ++side) {
		int *fds = side ? context->reference : context->actual;
		unsigned char byte;
		errno = 0;
		if (read(fds[1], &byte, 1) != -1 || (errno != EAGAIN && errno != EWOULDBLOCK)) return false;
	}
	return true;
}

// Run an independent native reference after Wove captures its unmodified result and errno.
static inline bool fixture_status(fixture_pty *context, int operation, int kind,
		int argument, int actual, int saved_errno) {
	int fd = kind < 0 ? -1 : context->reference[kind ? 2 : 1];
	errno = ERANGE;
	int expected;
	switch (operation) {
	case 0: expected = tcdrain(fd); break;
	case 1: expected = tcflow(fd, argument); break;
	case 2: expected = tcflush(fd, argument); break;
	case 3: expected = tcsendbreak(fd, argument); break;
	default: return false;
	}
	int native_errno = errno;
	bool valid = actual == expected && saved_errno == native_errno;
	if (!valid || (kind < 0 && (expected != -1 || native_errno != EBADF))
		|| (kind > 0 && expected != -1)) {
		fprintf(stderr, "terminal status mismatch: operation=%d kind=%d argument=%d actual=%d errno=%d native=%d errno=%d\n",
			operation, kind, argument, actual, saved_errno, expected, native_errno);
	}
	if (kind < 0) return valid && expected == -1 && native_errno == EBADF;
	if (kind > 0) return valid && expected == -1;
	if ((operation == 1 || operation == 2) && argument == -99)
		return valid && expected == -1 && native_errno == EINVAL;
	if (operation != 3 && expected != 0) return false;
	if (operation == 2 && (argument == TCOFLUSH || argument == TCIOFLUSH) && valid) {
		context->queued[0] = context->queued[1] = 0;
	}
	return valid;
}

// Report resource accounting after normal exit, early return or deliberately failed setup.
static inline bool fixture_clean(int drops) {
	return fixture_live_count == 0 && fixture_drop_count == drops && fixture_bad_close_count == 0;
}

#if defined(__APPLE__) || defined(__USE_XOPEN_EXTENDED) || defined(__USE_XOPEN2K8)
// Only the forked child becomes a session leader with its freshly acquired private controlling terminal.
static inline bool fixture_control(fixture_pty *context) {
	if (signal(SIGHUP, SIG_IGN) == SIG_ERR || signal(SIGTTOU, SIG_IGN) == SIG_ERR) return false;
	alarm(5);
	return setsid() != (pid_t)-1 && ioctl(context->actual[1], TIOCSCTTY, (void *)0) == 0;
}

// Query the same stable terminal independently and keep the exact pid_t result and errno.
static inline bool fixture_sid_status(fixture_pty *context, int kind, pid_t actual, int saved_errno) {
	int fd = fixture_fd(context, kind);
	errno = ERANGE;
	pid_t expected = tcgetsid(fd);
	int native_errno = errno;
	bool valid = actual == expected && saved_errno == native_errno;
	if (kind < 0) return valid && expected == (pid_t)-1 && native_errno == EBADF;
	if (kind > 0) return valid && expected == (pid_t)-1;
	return valid && expected == getpid() && expected == getsid(0);
}

// Reap the one bounded child and retain its ordinary Wove cleanup/exit result.
static inline bool fixture_wait(pid_t child) {
	int status = 0;
	pid_t observed;
	do { observed = waitpid(child, &status, 0); } while (observed == (pid_t)-1 && errno == EINTR);
	return observed == child && WIFEXITED(status) && WEXITSTATUS(status) == 42;
}
#endif

#endif
