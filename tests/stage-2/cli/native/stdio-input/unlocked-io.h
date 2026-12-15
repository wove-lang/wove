/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_UNLOCKED_IO_H
#define WOVE_UNLOCKED_IO_H
#include <stdbool.h>
#include <stdio.h>
FILE *unlocked_readonly(void);
void unlocked_remember(FILE *stream, FILE *reference);
bool unlocked_closed(void);
int unlocked_other_lock(FILE *stream);
int unlocked_byte(int character);
bool unlocked_write_reference(FILE *reference, int character, int actual);
bool unlocked_read_reference(FILE *reference, int actual);
bool unlocked_string_reference(FILE *reference, int actual);
bool unlocked_empty_reference(FILE *reference, int actual);
bool unlocked_string_contents(FILE *stream, FILE *reference);
bool unlocked_states(FILE *stream, FILE *reference);
#endif
