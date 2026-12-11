/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_MACRO_REFERENCES_H
#define WOVE_MACRO_REFERENCES_H
#include <stdint.h>
typedef int32_t Value;
static uint32_t fixture_evaluations;
/* Each authored indexed argument must evaluate exactly once despite macro reuse. */
static inline uint32_t fixture_index(void) { ++fixture_evaluations; return 0; }
/* Preserve the actual initialized readonly native scalar object. */
static inline int32_t fixture_read(const Value *value) { return *value; }
#define fixture_read(value) \
    ((void)sizeof(char[_Generic((value), const Value *: 1, default: -1)]), \
        (fixture_read)(value) + (fixture_read)(value))
/* Both native writes must reach the original mutable object. */
static inline int32_t fixture_write(Value *value) { return ++*value; }
#define fixture_write(value) \
    ((void)sizeof(char[_Generic((value), Value *: 1, default: -1)]), \
        (void)(fixture_write)(value), (fixture_write)(value))
/* Read and write each have one original index evaluation, independent of macro uses. */
static inline int32_t fixture_complete(void) { return fixture_evaluations == 2 ? 42 : 1; }
#endif
