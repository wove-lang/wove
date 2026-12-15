/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_UNLOCKED_STATE_H
#define WOVE_UNLOCKED_STATE_H
#include <stdbool.h>
#include <stdio.h>
FILE *query_open(void);
void query_remember(FILE *stream, FILE *reference);
bool query_state(FILE *stream, FILE *reference, int descriptor, int end, int failure);
bool query_read_reference(FILE *reference, int actual);
bool query_write_reference(FILE *reference, int character, int actual);
void query_clear_reference(FILE *reference);
bool query_clean(FILE *stream);
int query_other_lock(FILE *stream);
bool query_descriptor_closed(int descriptor);
bool query_all_closed(void);
#endif
