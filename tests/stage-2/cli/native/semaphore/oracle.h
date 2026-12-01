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
