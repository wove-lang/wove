// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <netdb.h>
#include <stdint.h>
#include <stddef.h>

#include <string.h>
#ifdef FIXTURE_GAI
// Compare a copied address-error message with a fresh native result.
static inline _Bool fixture_gai(const unsigned char *text, size_t length) { const char *expected = gai_strerror(EAI_NONAME); return expected && strlen(expected) == length && memcmp(text, expected, length) == 0; }
#endif
#ifdef FIXTURE_HOST
// Compare a copied host-error message with a fresh native result.
static inline _Bool fixture_host(const unsigned char *text, size_t length) { const char *expected = hstrerror(HOST_NOT_FOUND); return expected && strlen(expected) == length && memcmp(text, expected, length) == 0; }

#endif

// Identify the first mismatched error constant by its one-based position.
static inline int32_t fixture_constants(const int32_t *values)
{
	static const int32_t expected[] = {
		EAI_AGAIN, EAI_BADFLAGS, EAI_FAIL, EAI_FAMILY, EAI_MEMORY, EAI_NONAME,
		EAI_SERVICE, EAI_SOCKTYPE, EAI_SYSTEM, HOST_NOT_FOUND, TRY_AGAIN, NO_RECOVERY, NO_DATA
	};
	// Compare every binding with the corresponding value from the active native header.
	for (size_t i = 0; i < sizeof expected / sizeof expected[0]; ++i) {
		if (values[i] != expected[i]) return (int32_t)i + 1;
	}
	return 0;
}
