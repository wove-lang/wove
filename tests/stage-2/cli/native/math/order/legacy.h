// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_TEST_LEGACY_MATH_ORDER_H
#define WOVE_TEST_LEGACY_MATH_ORDER_H

// Reproduce the public by-value ordering prototypes from glibc before 2.31.
int totalorder(double left, double right);
int totalorderf(float left, float right);
int totalorderl(long double left, long double right);
int totalordermag(double left, double right);
int totalordermagf(float left, float right);
int totalordermagl(long double left, long double right);

#endif
