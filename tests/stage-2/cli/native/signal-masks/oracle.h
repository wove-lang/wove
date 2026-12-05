/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_SIGNAL_MASK_ORACLE_H
#define WOVE_SIGNAL_MASK_ORACLE_H
#include <signal.h>

int fixture_begin(void);
int fixture_finish(void);
int fixture_prepare(int threaded, int how, const sigset_t *set, int previous);
int fixture_match(int result, int observed_errno, const sigset_t *previous);
int fixture_pending(const sigset_t *observed);
int fixture_errno(void);
int fixture_deliveries(void);
int fixture_worker_start(void);
int fixture_worker_finish(void);
#endif
