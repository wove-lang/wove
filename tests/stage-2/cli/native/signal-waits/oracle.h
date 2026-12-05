/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "user.h"
int fixture_begin(int partial);
int fixture_prepare(int operation, int which, sigset_t *set);
int fixture_match(int result, int observed_errno, int selected, const sigset_t *set);
int fixture_errno(void);
int fixture_finish(void);
