// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_INCLUDE_A_H
#define WOVE_INCLUDE_A_H
#if !defined(WOVE_INCLUDE_PREREQUISITE)
#error "the bridge prerequisite must precede a.h"
#endif
#include <stdint.h>
typedef int32_t IncludeNumber;
// Supply a native value whose layout crosses a Wove-only interface.
static inline IncludeNumber fixture_box(void) { return 42; }
#endif
