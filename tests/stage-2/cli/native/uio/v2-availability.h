// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_TEST_UIO_V2_AVAILABILITY_H
#define WOVE_TEST_UIO_V2_AVAILABILITY_H
#include <limits.h>
#include <stdio.h>
#include <sys/uio.h>
#include <unistd.h>
#if defined(IOV_MAX) && defined(RWF_NOWAIT) && defined(RWF_APPEND)
// Ask Clang about the complete original native APIs and fixture observations under the unchanged profile.
static inline void fixture_uio_v2_available(void) {
 (void)&preadv2;
 (void)&pwritev2;
 (void)&fileno;
 (void)&pread;
 (void)&lseek;
}
#endif
#endif
