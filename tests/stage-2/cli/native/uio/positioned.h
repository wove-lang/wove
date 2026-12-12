/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_UIO_POSITIONED_ORACLE_H
#define WOVE_UIO_POSITIONED_ORACLE_H
#include "oracle.h"
/* Compare the real positioned call's original count, native offset, result and errno. */
static inline bool fixture_pwritev_error(int fd, ssize_t observed, int observed_errno, int count, off_t offset) {
 errno = 0;
 ssize_t actual = pwritev(fd, NULL, count, offset);
 return actual < 0 && observed == actual && observed_errno == errno && errno != 0;
}
#endif
