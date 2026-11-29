// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_FIXTURE_UNUSED_INLINE_H
#define WOVE_FIXTURE_UNUSED_INLINE_H

int fixture_uncertified_control(int value);

inline int fixture_c_inline(int value);

inline __attribute__((always_inline)) int fixture_c_inline(int value) {
    return value + 2;
}

inline int fixture_c_inline(int value);

#if defined(FIXTURE_INLINE_ADDRESS)
extern inline __attribute__((gnu_inline)) int fixture_c_address(int value) {
    int (*operation)(int) = &fixture_c_inline;
    return operation(value);
}
#endif

#if defined(FIXTURE_INLINE_EXTERNAL)
int fixture_c_inline(int value);
#endif

#endif
