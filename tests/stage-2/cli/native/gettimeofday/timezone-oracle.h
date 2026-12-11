/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_GETTIMEOFDAY_TIMEZONE_ORACLE_H
#define WOVE_GETTIMEOFDAY_TIMEZONE_ORACLE_H
#include "oracle.h"

/* Observe the selected libc's treatment of a caller-supplied timezone record. */
static inline bool fixture_timezone_result(int status, int observed_errno,
	const struct timezone *zone)
{
	struct timeval sample = {0, -1};
	struct timezone reference = {57, 91};
	errno = 73;
	int expected = gettimeofday(&sample, &reference);
	int expected_errno = errno;
	return status == expected && observed_errno == expected_errno &&
		zone->tz_minuteswest == reference.tz_minuteswest &&
		zone->tz_dsttime == reference.tz_dsttime;
}

#if defined(__APPLE__)
/* macOS admits a timezone-only query; Linux's present-time contract is separate. */
static inline bool fixture_timezone_only_result(int status, int observed_errno,
	const struct timezone *zone)
{
	struct timezone reference = {57, 91};
	errno = 73;
	int expected = gettimeofday(NULL, &reference);
	int expected_errno = errno;
	return status == expected && observed_errno == expected_errno &&
		zone->tz_minuteswest == reference.tz_minuteswest &&
		zone->tz_dsttime == reference.tz_dsttime;
}
#endif
#endif
