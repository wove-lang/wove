/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_SELECT_ORACLE_H
#define WOVE_SELECT_ORACLE_H
#include <sys/select.h>
#include <sys/time.h>
#include <time.h>
int fixture_open(int partial);
int fixture_reader(void);
int fixture_writer(void);
int fixture_bound(void);
int fixture_prepare(int step);
int fixture_compare(int step, int status, const fd_set *read, const fd_set *write,
    const fd_set *error, const struct timeval *timeout, const struct timespec *stamp);
int fixture_cleanup(void);
#if defined(__APPLE__) || defined(_POSIX_C_SOURCE) || defined(_GNU_SOURCE)
#include <signal.h>
int fixture_signal_begin(sigset_t *mask);
int fixture_signal_queue(void);
int fixture_signal_compare(int status, const struct timespec *timeout);
#endif
#endif
