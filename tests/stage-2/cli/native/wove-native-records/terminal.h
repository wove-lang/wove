// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_FIXTURE_WOVE_NATIVE_TERMINAL_H
#define WOVE_FIXTURE_WOVE_NATIVE_TERMINAL_H

#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stddef.h>
#include <termios.h>
#include <unistd.h>
#ifdef __APPLE__
#include <util.h>
#else
#include <pty.h>
#endif

static int fixture_terminal_master = -1;
static int fixture_terminal_slave = -1;

// Set up an isolated terminal; all actual settings calls remain Wove bridge calls.
static inline int32_t fixture_terminal_open(void) {
	if (openpty(&fixture_terminal_master, &fixture_terminal_slave, NULL, NULL, NULL) != 0)
		return -1;
	return fixture_terminal_slave;
}

// Close both private descriptors and verify cleanup, even after an early helper return.
static inline int32_t fixture_terminal_close(void) {
	int32_t result = 0;
	if (fixture_terminal_slave >= 0) {
		int fd = fixture_terminal_slave;
		fixture_terminal_slave = -1;
		if (close(fd) != 0 || fcntl(fd, F_GETFD) != -1 || errno != EBADF)
			result = 1;
	}
	if (fixture_terminal_master >= 0) {
		int fd = fixture_terminal_master;
		fixture_terminal_master = -1;
		if (close(fd) != 0 || fcntl(fd, F_GETFD) != -1 || errno != EBADF)
			result = 1;
	}
	return result;
}

#endif
