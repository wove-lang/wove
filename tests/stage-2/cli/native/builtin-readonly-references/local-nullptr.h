/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_LOCAL_NULLPTR_ALIAS_H
#define WOVE_LOCAL_NULLPTR_ALIAS_H
#include <stddef.h>
#include <stdint.h>
typedef nullptr_t AliasNull;
/* Supply an initialized native null-pointer scalar, not a borrowed pointer value. */
static inline AliasNull alias_local_null(void) { return nullptr; }
/* Distinguish the scalar object's address from the alias pointer slot. */
static inline int32_t alias_null_check(const AliasNull *alias, const AliasNull *original) { return alias == original && *alias == nullptr ? 42 : 1; }
#endif
