/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_SIGNAL_MESSAGES_ORACLE_H
#define WOVE_SIGNAL_MESSAGES_ORACLE_H
#include <stdint.h>
#include <stdbool.h>
#if defined(__APPLE__)
typedef unsigned int FixtureSignalNumber;
#else
typedef int FixtureSignalNumber;
#endif
int fixture_open(void);
int64_t fixture_number(int slot);
bool fixture_value(int slot, FixtureSignalNumber observed);
int fixture_begin(void);
int fixture_compare(int slot, int prefix);
int fixture_cleanup(void);
#endif
