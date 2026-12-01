// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <sys/socket.h>
#include <stdint.h>
#include <stddef.h>

#include <errno.h>
static int observed_errno;
// Save the native invalid-descriptor listening result and errno together.
static inline int fixture_listen(void) { errno = 0; int value = listen(-1, 1); observed_errno = errno; return value; }
// Save the native invalid-descriptor shutdown result and errno together.
static inline int fixture_shutdown(void) { errno = 0; int value = shutdown(-1, SHUT_RDWR); observed_errno = errno; return value; }
// Read the errno saved immediately after the independent native operation.
static inline int fixture_errno(void) { return observed_errno; }

#ifdef TEST_MEMBER
// Read one selected native macro for the grouped Wove comparison.
static inline int fixture_integer(void) { return (int)TEST_MEMBER; }
#endif
