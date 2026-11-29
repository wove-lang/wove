// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stdbool.h>
typedef double ReviewAlias;

// Compare an ordinary native integer alias after classification.
static inline ReviewAlias collision_seed(void) { return 1.25; }
static inline bool collision_matches(ReviewAlias value) { return value == 1.25; }
