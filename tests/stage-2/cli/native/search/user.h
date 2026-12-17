// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <search.h>

// Check both the original scalar and the empty root supplied in second position.
static inline int tree_observe(int number, void *tree) { return tree ? -1 : number; }
