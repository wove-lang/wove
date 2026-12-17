// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <semaphore.h>
#include <stdint.h>

#include <errno.h>
static int observed_errno;
// Observe the native missing-name result and save errno immediately.
static inline int fixture_unlink(void) { errno = 0; int value = sem_unlink(""); observed_errno = errno; return value; }
// Return the saved errno after the native control call.
static inline int fixture_errno(void) { return observed_errno; }

#include <stdio.h>
#include <unistd.h>

// Keep concurrent test processes in separate POSIX namespaces.
static inline const char *fixture_name(void) {
 static char name[32];
 snprintf(name, sizeof name, "/wove-sem-%ld", (long)getpid());
 return name;
}
