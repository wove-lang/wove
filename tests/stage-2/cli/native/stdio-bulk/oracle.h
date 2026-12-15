/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_BULK_ORACLE_H
#define WOVE_BULK_ORACLE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
FILE *bulk_read_open(void);
FILE *bulk_write_open(void);
FILE *bulk_read_error_open(void);
FILE *bulk_write_error_open(void);
size_t bulk_max(void);
size_t bulk_top(void);
void bulk_remember(FILE *stream, FILE *reference);
bool bulk_closed(void);
int bulk_other_lock(FILE *stream);
bool bulk_prepare_read(FILE *reference, const unsigned char *bytes, size_t length, size_t start, size_t size, size_t count);
bool bulk_observe_read(FILE *stream, const unsigned char *bytes, size_t length, size_t actual);
bool bulk_prepare_write(FILE *reference, const unsigned char *bytes, size_t length, size_t start, size_t size, size_t count);
bool bulk_observe_write(FILE *stream, FILE *reference, const unsigned char *bytes, size_t length, size_t actual);
bool bulk_count_matches(size_t actual);
#endif
