// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <stdbool.h>
#include <stdio.h>
#include <wchar.h>
#include <wctype.h>
_Static_assert(__builtin_types_compatible_p(__typeof__(&btowc), wint_t (*)(int)), "btowc prototype");
_Static_assert(__builtin_types_compatible_p(__typeof__(&wctob), int (*)(wint_t)), "wctob prototype");
_Static_assert(_Generic(WEOF, wint_t: 1, default: 0), "WEOF retains wint_t");
// Compare both successful conversion and the exact native failure value.
static inline bool fixture_btowc(int input, wint_t actual) { return actual == btowc(input); }
// Compare one native wide-to-byte conversion in the current initial shift state.
static inline bool fixture_wctob(wint_t input, int actual) { return actual == wctob(input); }
// Use the shared Wint identity across two provider interfaces.
static inline bool fixture_lower_byte(wint_t input, int actual) { return actual == wctob(towlower(input)); }
// Both explicit EOF conversion directions use the header's integer end marker.
static inline bool fixture_eof(int actual) { return actual == EOF; }
