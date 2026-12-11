/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_MACRO_REFERENCES_H
#define WOVE_MACRO_REFERENCES_H
#include <stdint.h>
typedef int32_t Value;
static uint32_t fixture_evaluations;
/* Each authored marker argument must evaluate exactly once despite macro reuse. */
static inline uint32_t fixture_tick(void) { ++fixture_evaluations; return 1; }
/* Preserve the actual initialized readonly native scalar object. */
static inline int32_t fixture_read(const Value *value, uint32_t tick) { return *value + (int32_t)tick - 1; }
#define fixture_read(value, tick) \
    ((void)sizeof(char[_Generic((value), const Value *: 1, default: -1)]), \
        (fixture_read)(value, tick) + (fixture_read)(value, tick))
/* Both native writes must reach the original mutable object. */
static inline int32_t fixture_write(Value *value, uint32_t tick) { *value += (int32_t)tick; return *value; }
#define fixture_write(value, tick) \
    ((void)sizeof(char[_Generic((value), Value *: 1, default: -1)]), \
        (void)(fixture_write)(value, tick), (fixture_write)(value, tick))
/* Read and write each have one original marker evaluation, independent of macro uses. */
static inline int32_t fixture_complete(void) { return fixture_evaluations == 2 ? 42 : 1; }
#endif
