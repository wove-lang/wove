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

#ifdef TEST_MEMBER
// Read one selected native macro for the grouped Wove comparison.
static inline int fixture_integer(void) { return (int)TEST_MEMBER; }
#endif
