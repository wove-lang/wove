// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <locale.h>
#include <stdbool.h>
#include <stdlib.h>

#if defined(__APPLE__)
typedef int fixture_width;
#else
typedef size_t fixture_width;
#endif

_Static_assert(_Generic((MB_CUR_MAX), fixture_width: 1, default: 0), "native MB_CUR_MAX type");

// Compare each Wove read against an independent expansion in the active locale.
static inline bool fixture_width_matches(fixture_width width)
{
	return width == MB_CUR_MAX;
}

// Query and reset the native conversion state using the header's NULL.
static inline int fixture_mblen_reset(void)
{
	return mblen(NULL, 0);
}

// Try the installed spellings for a UTF-8 locale within this test process.
static inline bool fixture_multibyte_locale(void)
{
	static const char *const candidates[] = {"C.UTF-8", "C.utf8", "en_US.UTF-8", "UTF-8", ""};
	// A recognized locale must actually change the multibyte limit.
	for (size_t i = 0; i < sizeof(candidates) / sizeof(candidates[0]); i++) {
		if (setlocale(LC_CTYPE, candidates[i]) != NULL && MB_CUR_MAX > 1) {
			return true;
		}
	}
	return false;
}

// Restore the default locale and confirm its single-byte limit.
static inline bool fixture_c_locale(void)
{
	return setlocale(LC_CTYPE, "C") != NULL && MB_CUR_MAX == 1;
}
