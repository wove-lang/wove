// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <stdbool.h>
#include <stdio.h>
void fixture_remember(FILE *stream);
bool fixture_same_identity(FILE *stream);
void fixture_prepare_errno(void);
int fixture_errno(void);
int fixture_state(FILE *stream);
bool fixture_matches(int kind, bool absent, int observed_errno, int initial_state, int byte);
bool fixture_cleanup_matches(void);
