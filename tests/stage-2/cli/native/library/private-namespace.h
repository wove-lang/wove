// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#pragma once
#include <stdint.h>
#if defined(WOVE_PRIVATE_TYPEDEF)
typedef int example_value;
#elif defined(WOVE_PRIVATE_INCOMPATIBLE)
int example_value(int);
#else
int32_t example_value(void);
#endif

#if defined(WOVE_PRIVATE_OBJECT_MACRO)
int32_t renamed_value(void);
#define example_value renamed_value
#elif defined(WOVE_PRIVATE_FUNCTION_MACRO)
#define example_value(...)
#endif
