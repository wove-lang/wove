// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <net/if.h>
#include <stdint.h>

#include <errno.h>
static int observed_errno;
// Observe the native missing-interface result and errno independently of the Wove adapter.
static inline unsigned int fixture_missing(void) { errno = 0; unsigned int value = if_nametoindex("wove-missing-if"); observed_errno = errno; return value; }
// Return the errno saved immediately after the native control call.
static inline int fixture_errno(void) { return observed_errno; }
