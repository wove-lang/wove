/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_SCOPED_NATIVE_FIELDS_H
#define WOVE_SCOPED_NATIVE_FIELDS_H
#include <stddef.h>
#include <stdint.h>
struct fixture_span { const unsigned char *data; size_t length; };
struct fixture_outer { struct fixture_span inner; };
struct fixture_span fixture_unknown(void);
/* Observe the original nested native value without dereferencing its pointer. */
static inline int32_t fixture_observe_outer(struct fixture_outer value) {
 return value.inner.data != NULL && value.inner.length == 3 ? 42 : 1;
}
#endif
