// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <stdbool.h>
#include <stdio.h>
#include <wchar.h>
#include <wctype.h>
#include <unistd.h>
_Static_assert(__builtin_types_compatible_p(__typeof__(&btowc), wint_t (*)(int)), "btowc prototype");
_Static_assert(__builtin_types_compatible_p(__typeof__(&wctob), int (*)(wint_t)), "wctob prototype");
_Static_assert(__builtin_types_compatible_p(__typeof__(&fwide), int (*)(FILE *, int)), "fwide prototype");
_Static_assert(__builtin_types_compatible_p(__typeof__(&fgetwc), wint_t (*)(FILE *)), "fgetwc prototype");
_Static_assert(__builtin_types_compatible_p(__typeof__(&getwc), wint_t (*)(FILE *)), "getwc prototype");
_Static_assert(__builtin_types_compatible_p(__typeof__(&getwchar), wint_t (*)(void)), "getwchar prototype");
_Static_assert(__builtin_types_compatible_p(__typeof__(&fputwc), wint_t (*)(wchar_t, FILE *)), "fputwc prototype");
_Static_assert(__builtin_types_compatible_p(__typeof__(&putwc), wint_t (*)(wchar_t, FILE *)), "putwc prototype");
_Static_assert(__builtin_types_compatible_p(__typeof__(&putwchar), wint_t (*)(wchar_t)), "putwchar prototype");
_Static_assert(__builtin_types_compatible_p(__typeof__(&ungetwc), wint_t (*)(wint_t, FILE *)), "ungetwc prototype");
_Static_assert(_Generic(WEOF, wint_t: 1, default: 0), "WEOF retains wint_t");
// Compare both successful conversion and the exact native failure value.
static inline bool fixture_btowc(int input, wint_t actual) { return actual == btowc(input); }
// Compare one native wide-to-byte conversion in the current initial shift state.
static inline bool fixture_wctob(wint_t input, int actual) { return actual == wctob(input); }
// Use the shared Wint identity across two provider interfaces.
static inline bool fixture_lower_byte(wint_t input, int actual) { return actual == wctob(towlower(input)); }
// Both explicit EOF conversion directions use the header's integer end marker.
static inline bool fixture_eof(int actual) { return actual == EOF; }

// Read every character written through Wove and restore the stream for Wove reads.
static inline bool fixture_wide_contents(FILE *stream) {
	rewind(stream);
	bool valid = fgetwc(stream) == L'A' && fgetwc(stream) == L'B'
		&& fgetwc(stream) == L'\0' && fgetwc(stream) == L'Z'
		&& fgetwc(stream) == WEOF && feof(stream) && !ferror(stream);
	rewind(stream);
	return valid;
}

// Keep the canonical wchar_t input distinct from wint_t on both native ABIs.
static inline bool fixture_wide_types(wchar_t character, wint_t result) {
	return character == L'Z' && result == (wint_t)character;
}

// Observe the first available descriptor without retaining one across a Wove scope.
static inline int fixture_available_descriptor(void) {
	int descriptor = dup(STDIN_FILENO);
	if (descriptor >= 0) close(descriptor);
	return descriptor;
}
