/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_TEST_MACRO_SOURCE_FLAGS_H
#define WOVE_TEST_MACRO_SOURCE_FLAGS_H
#include "native.h"
#if defined(SOURCE_TEST_ENUM)
enum { SOURCE_GUARD = SOURCE_BOUND };
#elif defined(SOURCE_TEST_BAD)
#define SOURCE_GUARD "not an integer bit"
#elif !defined(SOURCE_TEST_ABSENT)
#define SOURCE_GUARD SOURCE_BOUND
#endif
#endif
