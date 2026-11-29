// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stdbool.h>
typedef int ReviewAlias;
int wvpr_native_scalar_types_helper(void);
// Compare an ordinary native integer alias after classification.
static inline ReviewAlias collision_seed(void) { return 42; }
static inline bool collision_matches(ReviewAlias value) { return value == 42; }
