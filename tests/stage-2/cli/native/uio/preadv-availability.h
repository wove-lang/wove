// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_TEST_UIO_PREADV_AVAILABILITY_H
#define WOVE_TEST_UIO_PREADV_AVAILABILITY_H
#include <limits.h>
#include <stdio.h>
#include <sys/uio.h>
#include <unistd.h>
#if defined(IOV_MAX)
// Let Clang select complete original native declarations without extra feature macros or synthesized bounds.
static inline void fixture_preadv_available(void) {
 (void)&preadv;
 (void)&writev;
 (void)&fileno;
 (void)&lseek;
}
#endif
#endif
