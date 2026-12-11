/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_NAMED_SCALAR_ALIAS_H
#define WOVE_NAMED_SCALAR_ALIAS_H
#include "function-macro.h"
typedef uint32_t AliasWord;
/* Observe the original scalar object rather than a local alias pointer slot. */
static inline Address alias_scalar_address(const uint32_t *value) { return (uintptr_t)value; }
/* Keep the observed native alias's original storage across Wove forwarding. */
static inline Address alias_word_address(const AliasWord *value) { return (uintptr_t)value; }
/* Read through the exact native alias reference at the final helper. */
static inline uint32_t alias_word_read(const AliasWord *value) { return *value; }
/* Supply a genuine readonly native scalar formal with an independent pointer oracle. */
static inline int32_t alias_word_driver(int32_t (*action)(const AliasWord *, Address)) {
    const AliasWord value = 42;
    return action(&value, (uintptr_t)&value);
}
#endif
