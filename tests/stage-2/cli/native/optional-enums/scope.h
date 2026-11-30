// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_OPTIONAL_ENUM_SCOPE_H
#define WOVE_OPTIONAL_ENUM_SCOPE_H
#include "native.h"
static inline int local_enum(void) { enum { LOCAL_ONLY = 73 }; return LOCAL_ONLY; }
static inline int parameter_enum(enum { PARAMETER_ONLY = 9 } value) { return value; }
#endif
