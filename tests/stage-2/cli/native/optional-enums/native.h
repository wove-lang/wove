// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_OPTIONAL_ENUM_NATIVE_H
#define WOVE_OPTIONAL_ENUM_NATIVE_H
#include "values.h"
#ifdef DECLARE_EXTERNAL_ENUM
DECLARE_EXTERNAL_ENUM
#endif
#define INTEGER_MACRO 42
#define ENUM_ALIAS ENUM_POSITIVE
#ifdef ENABLE_ENUM
enum { ENUM_FEATURE = 42 };
#endif
#endif
