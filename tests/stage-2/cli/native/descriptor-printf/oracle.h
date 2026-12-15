/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_DESCRIPTOR_PRINTF_ORACLE_H
#define WOVE_DESCRIPTOR_PRINTF_ORACLE_H
#include <stdbool.h>
#include <stdio.h>
void descriptor_printf_remember(FILE *actual, FILE *reference);
bool descriptor_printf_closed(void);
void descriptor_printf_plain(FILE *reference);
void descriptor_printf_promoted(FILE *reference);
void descriptor_printf_invalid(int descriptor);
bool descriptor_printf_error(void);
bool descriptor_printf_observe(FILE *actual, FILE *reference, int result, int observed_errno);
#endif
