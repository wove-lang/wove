// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_TEST_UIO_WRITEV_AVAILABILITY_H
#define WOVE_TEST_UIO_WRITEV_AVAILABILITY_H
#include <limits.h>
#include <stdio.h>
#include <sys/uio.h>
#include <unistd.h>

#if defined(IOV_MAX)
// Let Clang select contexts with the native bound and every runtime fixture dependency.
static inline void fixture_writev_available(void) {
 (void)&writev;
 (void)&fileno;
 (void)&pread;
}
#endif
#endif
