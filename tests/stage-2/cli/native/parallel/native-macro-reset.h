// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_NATIVE_MACRO_RESET_H
#define WOVE_NATIVE_MACRO_RESET_H

#define FIXTURE_HEADER_ENTRY
#include "native-macro-reset-entry.h"

// The numbered name can add an extra no-op reset without changing the final table.
#if defined(FIXTURE_DIFFERENT_HISTORY) && __has_include("unit-0000000.c")
#undef FIXTURE_UNSET_MODE
#endif

#if defined(FIXTURE_MACRO_STACK)
#include "native-macro-reset-stack.h"
#else
#undef fixture_reset_value
#endif

#if defined(FIXTURE_POISON_NUMBERED)
#include "native-macro-reset-poison.h"
#endif

#if defined(FIXTURE_RESET_BUILTIN)
#undef __TIMESTAMP__
#endif

extern int fixture_reset_value(int value);
extern int fixture_initial_value(int value);

#endif
