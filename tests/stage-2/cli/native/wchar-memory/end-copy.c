/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include "end-copy.h"
#include <errno.h>

static wchar_t expected_destination[6];
static wchar_t expected_source[6];
static const wchar_t *original_destination;
static const wchar_t *original_source;
static const wchar_t *expected_result;
static int expected_errno;

/* Prepare an independent native wide-element copy and the original end address. */
bool wide_end_prepare(const wchar_t *destination, size_t length, size_t start,
                      const wchar_t *source, size_t width, size_t count) {
    /* Keep all native reference accesses inside the fixture's recorded storage. */
    if (length != 6 || width != 6 || start != 1 || count > 4) {
        return false;
    }
    wmemcpy(expected_destination, destination, length);
    wmemcpy(expected_source, source, width);
    errno = EDOM;
    wmemcpy(expected_destination + start, source + 1, count);
    expected_errno = errno;
    original_destination = destination;
    original_source = source;
    expected_result = destination + start + count;
    /* Wove deliberately reuses this source slot after its call-scoped loan ends. */
    expected_source[5] = 42;
    errno = EDOM;
    return true;
}

/* Compare the actual cursor, complete output, source preservation and native errno. */
bool wide_end_observe(wchar_t *result) {
    const int actual_errno = errno;
    return result == expected_result && actual_errno == expected_errno
        && wmemcmp(original_destination, expected_destination, 6) == 0
        && wmemcmp(original_source, expected_source, 6) == 0;
}
