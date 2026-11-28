// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_NATIVE_DECLARATION_MACROS_H
#define WOVE_NATIVE_DECLARATION_MACROS_H

#ifdef FIXTURE_EMPTY_LEAF
#define FIXTURE_LEAF
#else
#define FIXTURE_LEAF , __leaf__
#endif

#define FIXTURE_THROW __attribute__ ((__nothrow__ FIXTURE_LEAF))
#define FIXTURE_THROWNL __attribute__ ((__nothrow__))
#define FIXTURE_NTH(declaration) __attribute__ ((__nothrow__ FIXTURE_LEAF)) declaration
#define FIXTURE_NTHNL(declaration) __attribute__ ((__nothrow__)) declaration
#define FIXTURE_COLD __attribute__ ((__cold__))

#ifdef FIXTURE_REBOUND_LEAF
#undef FIXTURE_LEAF
#define FIXTURE_LEAF
#endif

#ifdef FIXTURE_DECLARATION_PAYLOAD
#define FIXTURE_EXTRA_ATTRIBUTE __attribute__((__deprecated__("fixture note")))
extern int fixture_extra(void) FIXTURE_EXTRA_ATTRIBUTE;
#endif

extern FIXTURE_NTH(int fixture_with_leaf(int value));
extern FIXTURE_NTHNL(int fixture_without_leaf(int value));
extern int fixture_suffix(int value) FIXTURE_THROWNL FIXTURE_COLD;

enum { FIXTURE_INPUT = -42 };

#if defined(__APPLE__)
int fixture_ordinary_score(int value) __asm__("_abs") FIXTURE_THROW;
#else
int fixture_ordinary_score(int value) __asm__("abs") FIXTURE_THROW;
#endif

#if defined(FIXTURE_CHANGED_ATTRIBUTE) && __has_include("unit-0000000.c")
int fixture_ordinary_score(int value) FIXTURE_THROWNL;
#else
int fixture_ordinary_score(int value) FIXTURE_COLD;
#endif

#endif
