// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stdint.h>

#if defined(require_zero) && (!defined(xyz) || xyz != 0)
#error "expected xyz to be forwarded with replacement value zero"
#endif

// Match the flag-selected Wove bridge member against the real preprocessor.
#ifdef xyz
static inline int32_t actual_enabled(void) { return 42; }
#else
static inline int32_t actual_disabled(void) { return 7; }
#endif
