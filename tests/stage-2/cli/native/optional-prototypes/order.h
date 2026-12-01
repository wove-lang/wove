// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stdint.h>

#ifdef WOVE_WITNESS_COLLISIONS
#include "./names.h"
#endif

typedef double OrderValue;
typedef unsigned int ProbeToken;

#if defined(WOVE_LEGACY)
static inline int32_t probe_order(OrderValue left, OrderValue right) {
    return left <= right ? 42 : 1;
}
#elif defined(WOVE_MUTABLE)
static inline int32_t probe_order(OrderValue *left, const OrderValue *right) {
    return *left <= *right ? 42 : 1;
}
#elif defined(WOVE_WRONG_RESULT)
static inline unsigned int probe_order(const OrderValue *left, const OrderValue *right) {
    return *left <= *right ? 42u : 1u;
}
#elif defined(WOVE_OLD_STYLE)
extern int32_t probe_order();
#elif !defined(WOVE_ABSENT)
static inline int32_t probe_order(const OrderValue *left, const OrderValue *right) {
    return *left <= *right ? 42 : 1;
}
#endif

static inline int32_t probe_peer(void) {
    return 7;
}

#ifdef WOVE_FUNCTION_MACRO
// Forward normally while retaining the two ordered values.
#define probe_order(left, right) (probe_order)((left), (right))
#endif

#ifdef WOVE_MULTILINE_ATTRIBUTE
__attribute__((annotate("unrelated\nattribute"))) extern int probe_annotation;
#endif
