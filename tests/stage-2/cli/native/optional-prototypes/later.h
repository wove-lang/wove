// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stdint.h>

static inline int32_t legacy_order(double left, double right) {
    return left <= right ? 42 : 1;
}
static inline int32_t probe_marker(void) {
    return 0;
}
#ifdef WOVE_NAMES_ONLY
#include "./names.h"
#else
#define probe_order legacy_order
#endif
