/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_UIO_SCATTER_POSITIONED_ORACLE_H
#define WOVE_UIO_SCATTER_POSITIONED_ORACLE_H
#include "scatter.h"
/* Compare the real positioned read's original count, native offset, result and errno. */
static inline bool fixture_preadv_error(int fd, ssize_t observed, int observed_errno, int count, off_t offset) {
 errno = 0;
 ssize_t actual = preadv(fd, NULL, count, offset);
 return actual < 0 && observed == actual && observed_errno == errno && errno != 0;
}
#endif
