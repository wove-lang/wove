// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_NATIVE_EXPANDED_TOKEN_MACROS_H
#define WOVE_NATIVE_EXPANDED_TOKEN_MACROS_H

# define FIXTURE_CAT(left, right) left ## right
#define FIXTURE_STR(word) #word
#define FIXTURE_FORWARD_CAT(left, right) FIXTURE_CAT(left, right)
#define FIXTURE_FORWARD_STR(word) FIXTURE_STR(word)

#ifdef FIXTURE_UNOBSERVED_EXPANSION
#define FIXTURE_UNUSED(word) #word
#endif

#ifdef FIXTURE_RESCAN_EXPANSION
#define fixture_plain_identity(value) value
#endif

#ifdef FIXTURE_RESERVED_EXPANSION
#include "expanded-token-reserved.h"
#endif

extern int (FIXTURE_CAT(fixture_plain_, identity))(int value);

#if defined(FIXTURE_CHANGED_EXPANSION) && __has_include("unit-0000000.c")
#if defined(__APPLE__)
extern int fixture_ordinary_score(int value) __asm__("_labs");
#else
extern int fixture_ordinary_score(int value) __asm__("labs");
#endif
#else
extern int FIXTURE_FORWARD_CAT(fixture_ordinary_, score)(int value)
#if defined(__APPLE__)
	__asm__("_" FIXTURE_FORWARD_STR(abs));
#else
	__asm__(FIXTURE_FORWARD_STR(abs));
#endif
#endif

enum { FIXTURE_INPUT = -42 };

#endif
