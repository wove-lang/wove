// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_ORDER_LEAF_B
#define WOVE_ORDER_LEAF_B
#if !defined(WOVE_ORDER_STATE) || WOVE_ORDER_STATE != 2
#error second dependency must follow first provider
#endif
#undef WOVE_ORDER_STATE
#define WOVE_ORDER_STATE 3
#endif
