// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_TEST_MATH_H
#define WOVE_TEST_MATH_H

#define isfinite(value) __builtin_isfinite(value)

#if defined(WOVE_LEGACY)
static inline double getpayload(double value) {
    return value;
}
#elif !defined(WOVE_ABSENT)
static inline double getpayload(const double *value) {
    return *value;
}
#endif

#endif
