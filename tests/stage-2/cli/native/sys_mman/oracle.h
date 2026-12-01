// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <sys/mman.h>
#include <stdint.h>
#include <stddef.h>

#include <errno.h>
#include <stdio.h>
#include <unistd.h>
static int observed_errno;
// Give this test process a unique POSIX shared-memory name for caller cleanup.
static inline const char *fixture_name(void) { static char name[64]; snprintf(name, sizeof name, "/wove-shm-%ld", (long)getpid()); return name; }
// Probe invalid lock flags without requesting page locks or changing process policy.
static inline int fixture_lock(void) { errno = 0; int value = mlockall(0); observed_errno = errno; return value; }
// Preserve the native unlock status even on hosts that do not implement process unlock.
static inline int fixture_unlock(void) { errno = 0; int value = munlockall(); observed_errno = errno; return value; }
// Return the native errno saved by the independent control call.
static inline int fixture_errno(void) { return observed_errno; }

#ifdef TEST_MEMBER
// Read one selected native macro for the grouped Wove comparison.
static inline int fixture_integer(void) { return (int)TEST_MEMBER; }
#endif
