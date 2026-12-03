// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_ORDER_B
#define WOVE_ORDER_B
#include "order-leaf-b.h"
#if WOVE_ORDER_STATE != 3
#error second provider must follow its dependency
#endif
#undef WOVE_ORDER_STATE
#define WOVE_ORDER_STATE 4
#endif
