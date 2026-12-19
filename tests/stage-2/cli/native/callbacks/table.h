// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <stddef.h>

// Exercise absence independently of the count before offering real entries.
static inline int visit(int (*run)(unsigned int, const char *const *, void *), void *arg) {
    const char *const values[] = {"", "A"};
    if (run(2, NULL, arg) != 1 || run(0, values, arg) != 2) {
        return -1;
    }
    return run(2, values, arg);
}
