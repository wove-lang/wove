/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_FILE_LOCKS_ORACLE_H
#define WOVE_FILE_LOCKS_ORACLE_H
#include <sys/file.h>
int fixture_flags(int shared, int exclusive, int nonblock, int unlock);
int fixture_open(void);
int fixture_descriptor(int step);
void fixture_prepare(void);
int fixture_compare(int step, int actual);
int fixture_cleanup(void);
#endif
