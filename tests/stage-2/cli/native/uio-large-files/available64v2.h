/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include <sys/uio.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/stat.h>
#include <limits.h>
/* Observe every native prerequisite without enabling features or supplying a bound. */
static inline void fixture_uio_available(void) {
 (void)&preadv64v2; (void)&pwritev64v2;
 (void)&lseek64; (void)&pread64; (void)&fstat64;
 (void)&tmpfile; (void)&fileno;
 int bound=IOV_MAX; (void)bound;
}
