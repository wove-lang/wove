/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_SIGNAL_TEXT_ORACLE_H
#define WOVE_SIGNAL_TEXT_ORACLE_H
#include <stdbool.h>
#include <stdint.h>
#if defined(__linux__) && defined(_GNU_SOURCE)
#include <locale.h>
bool fixture_capture_error(int number, locale_t locale);
#endif
int fixture_open(void);
int fixture_number(int slot);
bool fixture_errno(int slot, int observed);
void fixture_invalidate(int slot);
bool fixture_match(int slot, const unsigned char *text, uint32_t length, bool present);
int fixture_cleanup(void);
#endif
