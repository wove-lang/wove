/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_FILE_TIMES_ORACLE_H
#define WOVE_FILE_TIMES_ORACLE_H
#include <sys/time.h>
int fixture_open(void);
int fixture_cleanup(void);
int fixture_prepare(int kind, int flavor);
int fixture_compare(int kind, int flavor, int actual);
int fixture_inputs(const struct timeval values[3], int flavor);
#endif
