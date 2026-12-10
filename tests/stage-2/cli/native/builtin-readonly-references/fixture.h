/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>
/* Observe only the declared initialized invocation object. */
static inline int32_t fixture_i32(const int32_t *value) { return *value; }
/* Keep the key's independent native width and type observable. */
static inline int64_t fixture_i64(const int64_t *value) { return *value; }
/* The real caller explicitly supplies the actual target-native element width. */
static inline size_t fixture_width(void) { return sizeof(int32_t); }
/* A zero-count native operation must never enter this receiver. */
static inline int32_t fixture_forbidden(void) { abort(); }
