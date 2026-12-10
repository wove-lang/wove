// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_TEST_MUTABLE_NATIVE_CURSOR_H
#define WOVE_TEST_MUTABLE_NATIVE_CURSOR_H
#include <stdbool.h>
#include <stdint.h>
void *mutable_cursor(unsigned char *input, uint32_t count, uint32_t slot, int32_t absent);
void *mutable_pair(unsigned char *output, const unsigned char *input, uint32_t count, uint32_t slot);
uintptr_t plain_cursor(unsigned char *input, uint32_t count, uint32_t slot);
void *mutable_words(uint32_t *input, uint32_t count, uint32_t slot);
bool cursor_matches(void *cursor, uint32_t slot, uint32_t count, int32_t absent);
bool plain_matches(uintptr_t cursor, uint32_t slot);
void cursor_output(void *input, void **output);
void mutable_output(unsigned char *input, uint32_t count, void **output);
uint32_t next_start(void);
uint32_t next_count(void);
bool evaluated_once(void);
#endif
