// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_TEST_ULIMIT_ORACLE_H
#define WOVE_TEST_ULIMIT_ORACLE_H

#include <stdbool.h>
#include <sys/resource.h>
#include <ulimit.h>

_Static_assert(_Generic(&ulimit, long (*)(int, ...): 1, default: 0), "ulimit prototype");

// Compare the Wove-selected commands with the native constants.
static inline bool fixture_limit_commands(int get, int set)
{
	return get == UL_GETFSIZE && set == UL_SETFSIZE;
}

// Match the initial getter through the native carrier.
static inline bool fixture_initial_limit(long blocks)
{
	return blocks >= 0 && blocks == ulimit(UL_GETFSIZE);
}

// Request a small limit without raising the inherited limit.
static inline long fixture_request_limit(long current)
{
	return current < 128 ? current : 128;
}

// Check the actual process-local file-size limit in byte units.
static inline bool fixture_file_limit(long blocks)
{
	struct rlimit limit;
	return blocks >= 0 && blocks <= 128 && getrlimit(RLIMIT_FSIZE, &limit) == 0
		&& limit.rlim_cur == (rlim_t)blocks * 512;
}

#endif
