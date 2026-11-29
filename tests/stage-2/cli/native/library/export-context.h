/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */

#pragma once
#include <stdint.h>

#ifdef WOVE_EXPORT_REWRITE
int32_t Answer(void);
#define Answer RewrittenAnswer
#endif

#if defined(WOVE_REQUIRE_PIC) && !defined(__PIC__)
#define Answer RewrittenAnswer
#endif

// Supply a private native dependency without reserving the public export in Wove.
static inline int32_t fixture_answer(void) { return 42; }

#ifdef WOVE_EXPORT_COLLISION
// A selected bridge with an identical prototype still owns its native symbol.
static inline int32_t Answer(void) { return 42; }
#endif
