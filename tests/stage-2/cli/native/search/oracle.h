// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_SEARCH_ORACLE_H
#define WOVE_SEARCH_ORACLE_H
#include <search.h>
#include <stdint.h>
#include <stdlib.h>
// Keep the target-native element width visible as the original caller argument.
static inline size_t fixture_width(void) { return sizeof(int32_t); }
// Make zero-count callbacks and callbacks after failed bounds or width checks fail visibly.
static inline int32_t fixture_forbidden(void) { abort(); }
#endif
