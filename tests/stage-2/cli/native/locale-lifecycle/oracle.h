// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_LOCALE_LIFECYCLE_ORACLE_H
#define WOVE_LOCALE_LIFECYCLE_ORACLE_H
#include "user.h"
#include <stdbool.h>
#include <langinfo.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>

// Observe the acquired locale through a native POSIX query without changing ambient state or intercepting any lifecycle API.
static inline bool fixture_locale_has_dot_radix(locale_t locale) {
    const char *radix = nl_langinfo_l(RADIXCHAR, locale);
    return radix != NULL && strcmp(radix, ".") == 0;
}
#if defined(__APPLE__)
// Compare the failure and errno with a direct native invocation using all of the same caller operands.
static inline bool fixture_newlocale_failure(int32_t mask, const char *name, locale_t base, int32_t error) {
    errno = 0;
    locale_t reference = newlocale(mask, name, base);
    int expected_error = errno;
    // Unexpected acquisition is still released; the caller's independent base is never consumed on Darwin.
    if (reference != NULL) {
        (void)freelocale(reference);
        return false;
    }
    return error == expected_error;
}
#endif
#if defined(__linux__)
// Select a real multibyte global locale before any acquisition so duplication exercises allocated native ownership.
static inline bool fixture_select_utf8(void) {
    return setlocale(LC_ALL, "C.UTF-8") != NULL || setlocale(LC_ALL, "C.utf8") != NULL;
}

// Restore process-global state without changing the independently acquired snapshots.
static inline bool fixture_restore_c(void) {
    return setlocale(LC_ALL, "C") != NULL;
}

// Observe the snapshot after its source owner or original process-global locale has gone away.
static inline bool fixture_locale_is_utf8(locale_t locale) {
    return strcmp(nl_langinfo_l(CODESET, locale), "UTF-8") == 0;
}
#endif
#endif
