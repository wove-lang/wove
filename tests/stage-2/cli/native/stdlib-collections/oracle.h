// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_STDLIB_COLLECTIONS_ORACLE_H
#define WOVE_STDLIB_COLLECTIONS_ORACLE_H
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
// Supply the actual native element width as an explicit caller operand.
static inline size_t fixture_width(void) { return sizeof(int32_t); }
// Read the distinct native alias through its original invocation pointer.
static inline int32_t fixture_read(const int32_t *value) { return *value; }
// Make any forbidden zero-count comparator invocation observable.
static inline int32_t fixture_forbidden(void) { abort(); }
#endif
