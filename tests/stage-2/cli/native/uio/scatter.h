/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_UIO_SCATTER_ORACLE_H
#define WOVE_UIO_SCATTER_ORACLE_H
#include <errno.h>
#include <stdbool.h>
#include <sys/types.h>
#include <sys/uio.h>
/* Compare the complete result and errno with the real original native read count. */
static inline bool fixture_readv_error(int fd, ssize_t observed, int observed_errno, int count) {
 errno = 0;
 ssize_t actual = readv(fd, NULL, count);
 return actual < 0 && observed == actual && observed_errno == errno && errno != 0;
}
/* Preserve the native zero-count result, including a platform's rejection of an absent vector. */
static inline bool fixture_readv_zero(int fd, ssize_t observed, int observed_errno) {
 errno = 0;
 ssize_t actual = readv(fd, NULL, 0);
 return observed == actual && (actual >= 0 || observed_errno == errno);
}
#endif
