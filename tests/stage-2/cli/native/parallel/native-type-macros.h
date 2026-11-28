// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_NATIVE_TYPE_MACROS_H
#define WOVE_NATIVE_TYPE_MACROS_H

#define FIXTURE_VOID void
#define FIXTURE_POINTER FIXTURE_VOID *
#define FIXTURE_QUALIFIED const FIXTURE_VOID * const *
#define FIXTURE_ALIAS FIXTURE_QUALIFIED
#define FIXTURE_COUNT unsigned long int
#define FIXTURE_RESULT int
#define FIXTURE_RESULT_ALIAS FIXTURE_RESULT

#ifdef FIXTURE_REBOUND_TYPE
#undef FIXTURE_POINTER
#define FIXTURE_POINTER volatile void *
#endif

#ifdef FIXTURE_TYPE_CYCLE
#define FIXTURE_CYCLE_A FIXTURE_CYCLE_B
#define FIXTURE_CYCLE_B FIXTURE_CYCLE_A
#endif

#if defined(FIXTURE_CHANGED_TYPE) && __has_include("unit-0000000.c")
typedef FIXTURE_POINTER * fixture_header_type;
#else
typedef FIXTURE_ALIAS fixture_header_type;
#endif

typedef FIXTURE_POINTER fixture_pointer;
typedef FIXTURE_COUNT fixture_count;
struct fixture_type_fields {
	fixture_header_type header;
	FIXTURE_ALIAS direct;
	FIXTURE_COUNT count;
};

extern int fixture_probe_type(fixture_header_type value, FIXTURE_ALIAS direct);
enum { FIXTURE_INPUT = -42 };

#if defined(__APPLE__)
extern FIXTURE_RESULT_ALIAS fixture_ordinary_score(FIXTURE_RESULT value) __asm__("_abs");
#else
extern FIXTURE_RESULT_ALIAS fixture_ordinary_score(FIXTURE_RESULT value) __asm__("abs");
#endif

#endif
