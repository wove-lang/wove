/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_FLUSH_ORACLE_H
#define WOVE_FLUSH_ORACLE_H
#include <stdbool.h>
#include <stdio.h>
FILE *flush_open(void);
void flush_remember(FILE *first, FILE *second, FILE *reference, FILE *other_reference);
bool flush_closed(void);
int flush_other_lock(FILE *stream);
void flush_prepare_all(void);
void flush_reset_errno(void);
void flush_prepare_one(FILE *reference);
bool flush_pending(FILE *first, FILE *second);
bool flush_observe_one(FILE *first, FILE *second, FILE *reference, FILE *other_reference, int actual);
bool flush_observe_all(FILE *first, FILE *second, FILE *reference, FILE *other_reference, int actual);
#endif
