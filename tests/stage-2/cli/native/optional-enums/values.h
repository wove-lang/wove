// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_OPTIONAL_ENUM_VALUES_H
#define WOVE_OPTIONAL_ENUM_VALUES_H
enum NativeValues { ENUM_ZERO, ENUM_ONE, ENUM_NEGATIVE = -17, ENUM_POSITIVE = 42 };
#define DECLARE_NATIVE_ENUM(name) enum { name = 23 };
DECLARE_NATIVE_ENUM(ENUM_EXPANDED)
struct NativeRecord { enum { ENUM_RECORD = 31 } member; };
#endif
