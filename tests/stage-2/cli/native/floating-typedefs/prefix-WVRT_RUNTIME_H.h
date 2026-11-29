// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// Resolve native storage before the runtime header introduces its definitions.
#ifdef WVRT_RUNTIME_H
typedef float ReviewAlias;
#else
typedef int ReviewAlias;
#endif
#include <stdbool.h>

// Preserve the exact header-selected alias in both directions.
static inline ReviewAlias collision_seed(void) { return 42; }
static inline bool collision_matches(ReviewAlias value) { return value == 42; }
