// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_TEST_UIO_PWRITEV_AVAILABILITY_H
#define WOVE_TEST_UIO_PWRITEV_AVAILABILITY_H
#include "writev-availability.h"

#if defined(IOV_MAX)
// Keep positioned execution dependent on its own actual declaration and seek observation.
static inline void fixture_pwritev_available(void) {
 (void)&pwritev;
 (void)&lseek;
}
#endif
#endif
