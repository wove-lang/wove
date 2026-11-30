// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_DESCRIPTOR_LIFETIME_LOCALE_H
#define WOVE_DESCRIPTOR_LIFETIME_LOCALE_H

#include <locale.h>
#include <stdbool.h>
#include <wctype.h>
#ifdef __APPLE__
#include <xlocale.h>
#endif

// Compare the real zero-result contract using the selected native carrier.
static inline bool fixture_class_absent(wctype_t descriptor)
{
	return descriptor == (wctype_t)0;
}

#endif
