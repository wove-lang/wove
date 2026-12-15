/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_LARGE_FILE_ORACLE_H
#define WOVE_LARGE_FILE_ORACLE_H
#include <stdbool.h>
#include <stdio.h>
#include <sys/types.h>
#if defined(WOVE_LARGE_64)
typedef off64_t LargeOffset;
#else
typedef off_t LargeOffset;
#endif
bool large_setup(void);
bool large_cleanup(void);
void large_remember(FILE *actual, FILE *reference);
void large_original(FILE *actual);
bool large_dropped(void);
FILE *large_reference_tmp(void);
FILE *large_reference_open(void);
FILE *large_pipe(void);
LargeOffset large_wide(void);
LargeOffset large_negative(void);
LargeOffset large_zero(void);
void large_prepare_seek(FILE *reference, LargeOffset offset, int origin);
bool large_seek_matches(FILE *actual, FILE *reference, int result, int observed_errno);
void large_prepare_tell(FILE *reference);
bool large_tell_matches(FILE *actual, FILE *reference, LargeOffset result, int observed_errno);
bool large_empty(FILE *actual, FILE *reference);
int large_reference_byte(FILE *reference);
bool large_constructor_matches(FILE *actual, FILE *reference, int observed_errno);
bool large_byte_matches(FILE *actual, FILE *reference, int result, int observed_errno);
bool large_missing_open(int observed_errno);
int large_state(FILE *stream);
bool large_reopen_named(FILE *actual, int observed_errno, int state, int byte);
bool large_reopen_null(FILE *actual, int observed_errno, int state, int byte);
bool large_reopen_missing(FILE *actual, int observed_errno, int state, int byte);
bool large_iso_bytes(FILE *actual, int result, int observed_errno);
bool large_iso_missing(int observed_errno);
#endif
