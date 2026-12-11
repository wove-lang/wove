/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_GETTIMEOFDAY_ABSENT_ORACLE_H
#define WOVE_GETTIMEOFDAY_ABSENT_ORACLE_H
#include "oracle.h"

#if defined(__APPLE__)
/* Match the native macOS status and errno when neither output is requested. */
static inline bool fixture_absent_result(int status, int observed_errno)
{
	errno = 73;
	int expected = gettimeofday(NULL, NULL);
	return status == expected && observed_errno == errno;
}
#endif
#endif
