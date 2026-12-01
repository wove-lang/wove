// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include "user.h"

#ifdef WOVE_TEST_COLLATION
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
_Static_assert(_Generic(&strcoll_l, int (*)(const char *, const char *, locale_t): 1, default: 0), "native strcoll_l prototype");
_Static_assert(_Generic(&strxfrm_l, size_t (*)(char *, const char *, size_t, locale_t): 1, default: 0), "native strxfrm_l prototype");

// Select independent native inputs without inspecting the Wove source view.
static inline const char *fixture_xfrm_input(int32_t kind)
{
	return kind == 0 ? "" : kind == 1 ? "abc" : "abd";
}

// Preserve the native required length even when the local destination is truncated.
static inline size_t fixture_xfrm_required(int32_t kind, size_t capacity)
{
	char output[5];
	locale_t locale = newlocale(LC_COLLATE_MASK, "C", (locale_t)0);
	if (locale == (locale_t)0) { abort(); }
	size_t required = strxfrm_l(output, fixture_xfrm_input(kind), capacity, locale);
	freelocale(locale);
	return required;
}

// Read only a complete native reference key, including its terminating NUL.
static inline unsigned char fixture_xfrm_byte(int32_t kind, int32_t index)
{
	char output[5];
	locale_t locale = newlocale(LC_COLLATE_MASK, "C", (locale_t)0);
	if (locale == (locale_t)0) { abort(); }
	(void)strxfrm_l(output, fixture_xfrm_input(kind), sizeof output, locale);
	freelocale(locale);
	return (unsigned char)output[index];
}

// Use a separately owned C locale without changing the process-wide locale.
static inline int32_t fixture_collation(int32_t kind)
{
	locale_t locale = newlocale(LC_COLLATE_MASK, "C", (locale_t)0);
	if (locale == (locale_t)0) { abort(); }
	int value = kind == 0 ? strcoll_l("", "", locale)
		: kind == 1 ? strcoll_l("abc", "abd", locale) : strcoll_l("abd", "abc", locale);
	freelocale(locale);
	return value;
}

// Exercise the real native count width before any destination access.
static inline size_t fixture_xfrm_maximum(void)
{
	return SIZE_MAX;
}

#endif
