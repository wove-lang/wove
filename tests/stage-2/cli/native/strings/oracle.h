// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <strings.h>
#include <stdint.h>

#ifdef WOVE_TEST_LEGACY_SEARCH
#include <stdbool.h>
#include <errno.h>

// Establish identical native errno before the observed and independent calls.
static inline void fixture_legacy_prepare(void) { errno = EDOM; }

// Observe the actual native result address and errno without copying or translating it.
static inline bool fixture_legacy_search(const char *text, int32_t character, char *observed) {
 const int actual_errno = errno;
 errno = EDOM;
#ifdef WOVE_TEST_RINDEX
 char *expected = rindex(text, character);
#else
 char *expected = index(text, character);
#endif
 return observed == expected && actual_errno == errno;
}
#endif
