// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_TEST_NATIVE_CHAR_CONTRACTS_H
#define WOVE_TEST_NATIVE_CHAR_CONTRACTS_H
#include <errno.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
// Observe only a defined live cursor into its actual original owner.
static inline bool fixture_at(char *cursor, const char *input, uint32_t offset) { return cursor == input + offset; }
// Compare defined invalid-base scalar and errno results; neither end slot is read.
static inline bool fixture_invalid_signed(const char *text, const char *old, int32_t base,
    int32_t operation, int64_t actual, int64_t repeated, int32_t actual_errno, int32_t repeated_errno) {
    char *end = (char *)old + strlen(old);
    errno = 0;
    int64_t expected = operation == 0 ? strtol(text, &end, base)
        : operation == 1 ? strtoll(text, &end, base) : strtoimax(text, &end, base);
    int expected_errno = errno;
    errno = 0;
    int64_t without = operation == 0 ? strtol(text, NULL, base)
        : operation == 1 ? strtoll(text, NULL, base) : strtoimax(text, NULL, base);
    return actual == expected && repeated == without && actual_errno == expected_errno && repeated_errno == errno;
}
// Preserve unsigned native results and both supplied/null destinations without reading an unspecified end.
static inline bool fixture_invalid_unsigned(const char *text, const char *old, int32_t base,
    int32_t operation, uint64_t actual, uint64_t repeated, int32_t actual_errno, int32_t repeated_errno) {
    char *end = (char *)old + strlen(old);
    errno = 0;
    uint64_t expected = operation == 0 ? strtoul(text, &end, base)
        : operation == 1 ? strtoull(text, &end, base) : strtoumax(text, &end, base);
    int expected_errno = errno;
    errno = 0;
    uint64_t without = operation == 0 ? strtoul(text, NULL, base)
        : operation == 1 ? strtoull(text, NULL, base) : strtoumax(text, NULL, base);
    return actual == expected && repeated == without && actual_errno == expected_errno && repeated_errno == errno;
}
#endif
