// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include "user.h"
#include <errno.h>
#include <stdbool.h>

// Compare in the same process without assuming either value of the taint flag.
static inline bool matches_native(int value, int observed_errno) {
    errno = EDOM;
    int expected = issetugid();
    return value == expected && observed_errno == errno;
}
