// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_ORDER_ROOT
#define WOVE_ORDER_ROOT
#include "order-a.h"
#include "order-b.h"
/* Observe native include ordering without reading header or generated C text. */
static inline int fixture_order(void) { return WOVE_ORDER_STATE == 4 ? 42 : -1; }
#endif
