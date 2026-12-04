// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stdint.h>

// All duplication wrappers and lifecycle checks use this single native state owner.
uint32_t fixture_dup_calls;
uint32_t fixture_dup_releases;
uint32_t fixture_dup_failures;
int fixture_dup_fail;
int fixture_dup_seed;
void *fixture_dup_pending;
