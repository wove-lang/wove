/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_DUPLICATE_ORACLE_H
#define WOVE_DUPLICATE_ORACLE_H
#include <stdbool.h>
typedef struct duplicate_context duplicate_context;
duplicate_context *duplicate_new(void);
void duplicate_drop(duplicate_context *context);
int duplicate_source(const duplicate_context *context);
int duplicate_target(const duplicate_context *context);
bool duplicate2_prepare(duplicate_context *context, int target);
bool duplicate3_prepare(duplicate_context *context, int target, int flags);
bool duplicate_observe(duplicate_context *context, int target, int actual, int actual_errno);
bool duplicate_clean(void);
#endif
