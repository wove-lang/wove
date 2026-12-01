/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_TEST_INLINE_CONST_SCALAR_H
#define WOVE_TEST_INLINE_CONST_SCALAR_H
#include <stdint.h>
typedef const uint16_t fixture_const_word;
typedef struct { fixture_const_word words[2]; } FixtureConstRecord;
#endif
