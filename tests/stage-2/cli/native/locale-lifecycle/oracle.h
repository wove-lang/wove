// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_LOCALE_LIFECYCLE_ORACLE_H
#define WOVE_LOCALE_LIFECYCLE_ORACLE_H
#include "user.h"
#include <stdbool.h>
#include <langinfo.h>
#include <string.h>

// Observe the acquired locale through a native POSIX query without changing ambient state or intercepting any lifecycle API.
static inline bool fixture_locale_is_c(locale_t locale) {
    const char *radix = nl_langinfo_l(RADIXCHAR, locale);
    return radix != NULL && strcmp(radix, ".") == 0;
}
#endif
