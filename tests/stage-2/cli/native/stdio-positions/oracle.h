/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_POSITION_ORACLE_H
#define WOVE_POSITION_ORACLE_H
#include <stdbool.h>
#include <stdio.h>
FILE *position_stream(void);
int position_reference_byte(FILE *stream);
int position_reference_push(FILE *stream);
bool position_reference_tail(FILE *stream);
void position_capture_reference(FILE *stream);
void position_restore_reference(FILE *stream);
bool position_matches(FILE *actual, FILE *reference, int result, int observed_errno);
FILE *position_pipe(void);
void position_remember(FILE *actual, FILE *reference);
bool position_closed(void);
void position_failure_reference(FILE *stream);
#endif
