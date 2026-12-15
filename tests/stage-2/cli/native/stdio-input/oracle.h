// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_STDIO_INPUT_ORACLE_H
#define WOVE_STDIO_INPUT_ORACLE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <wchar.h>
#if defined(WOVE_INPUT_WIDE)
typedef wchar_t TestElement;
#else
typedef char TestElement;
#endif
FILE *unlocked_writeonly(void);
bool input_setup(void);
FILE *input_open(uint32_t index);
int input_capacity(uint32_t index);
bool input_prepare(FILE *stream, const TestElement *output, size_t length, size_t start, int capacity);
bool input_observe(TestElement *result);
bool input_pointer(TestElement *result);
bool input_close_status(int status);
#endif
