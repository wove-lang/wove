// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_BOUNDED_SUBSTRING_ORACLE_H
#define WOVE_BOUNDED_SUBSTRING_ORACLE_H
#include <stdbool.h>
#include <string.h>
#include <errno.h>
// Compare the native original pointer, absence and errno without granting a Wove view or position.
static inline bool bounded_observe(const char *input, const char *needle, size_t count, char *actual, int error) {
    errno = EDOM;
    char *expected = (strnstr)(input, needle, count);
    return actual == expected && error == errno;
}
// Observe original-start identity independently of count argument lowering.
static inline bool bounded_start(const char *input, char *actual) { return actual == input; }
#endif
