// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_FIXTURE_UNUSED_STATIC_INLINE_H
#define WOVE_FIXTURE_UNUSED_STATIC_INLINE_H

int fixture_uncertified_control(int value);

static inline int fixture_static_inline(int value);

#if defined(FIXTURE_STATIC_INLINE_USED)
__attribute__((used))
#endif
static inline int fixture_static_inline(int value) {
    value += 2;
    return value;
}

static inline int fixture_static_inline(int value);

#if defined(FIXTURE_STATIC_INLINE_ADDRESS)
static inline int fixture_static_address(int value) {
    int (*operation)(int) = &fixture_static_inline;
    return operation(value);
}
#endif

#endif
