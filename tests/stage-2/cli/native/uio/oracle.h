/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_UIO_ORACLE_H
#define WOVE_UIO_ORACLE_H
#include <errno.h>
#include <stdbool.h>
#include <sys/types.h>
#include <sys/uio.h>
/* Compare the complete result and errno with the real original native call, preserving the original invalid count. */
static inline bool fixture_writev_error(int fd, ssize_t observed, int observed_errno, int count) {
 errno = 0;
 ssize_t actual = writev(fd, NULL, count);
 return actual < 0 && observed == actual && observed_errno == errno && errno != 0;
}
/* Preserve the native zero-count result, including a platform's native rejection of an absent vector. */
static inline bool fixture_writev_zero(int fd, ssize_t observed, int observed_errno) {
 errno = 0;
 ssize_t actual = writev(fd, NULL, 0);
 return observed == actual && (actual >= 0 || observed_errno == errno);
}
#if defined(TEST_MEMBER)
/* Observe the original optional native flag value without a numeric compatibility table. */
static inline bool fixture_uio_v2_value(int value) { return value == TEST_MEMBER; }
#endif
#endif
