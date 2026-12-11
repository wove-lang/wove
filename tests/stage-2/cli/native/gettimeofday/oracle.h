/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_GETTIMEOFDAY_ORACLE_H
#define WOVE_GETTIMEOFDAY_ORACLE_H
#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <sys/time.h>

/* Compare the original native record fields, status and errno with a C query. */
static inline bool fixture_time_result(int status, int observed_errno,
	const struct timeval *sample, time_t seconds, suseconds_t micros)
{
	if (sample->tv_sec != seconds || sample->tv_usec != micros) return false;
	struct timeval reference = {0, -1};
	errno = 73;
	int expected = gettimeofday(&reference, NULL);
	int expected_errno = errno;
	return status == expected && observed_errno == expected_errno &&
		(status != 0 || (sample->tv_usec >= 0 && sample->tv_usec < 1000000));
}
#endif
