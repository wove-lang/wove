// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_PARALLEL_NATIVE_STATIC_ASSERTIONS_H
#define WOVE_PARALLEL_NATIVE_STATIC_ASSERTIONS_H

typedef struct {
    unsigned char bytes[4];
} FixtureBuffer;

_Static_assert(sizeof(FixtureBuffer) == 4, "buffer size");
_Static_assert(_Alignof(FixtureBuffer) == _Alignof(unsigned char), "buffer alignment");

#if defined(FIXTURE_ASSERT_CHANGED)
_Static_assert(sizeof(FixtureBuffer) > 2, "buffer capacity");
#elif defined(FIXTURE_ASSERT_FALSE)
_Static_assert(sizeof(FixtureBuffer) > 4, "buffer capacity");
#elif defined(FIXTURE_ASSERT_UNSUPPORTED)
enum { FixtureMinimum = 1 };
_Static_assert(sizeof(FixtureBuffer) > FixtureMinimum, "buffer capacity");
#else
_Static_assert(sizeof(FixtureBuffer) > 1, "buffer capacity");
#endif

#if __STDC_VERSION__ >= 202311L
static_assert(true);
#endif

int fixture_uncertified_control(int value);

#endif
