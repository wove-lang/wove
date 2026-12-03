// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_ORDER_A
#define WOVE_ORDER_A
#include "order-leaf-a.h"
#if WOVE_ORDER_STATE != 1
#error first provider must follow its dependency
#endif
#undef WOVE_ORDER_STATE
#define WOVE_ORDER_STATE 2
#endif
