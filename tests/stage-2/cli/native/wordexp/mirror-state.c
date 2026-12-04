// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// Native producers, destructors and trap observers share one mirror state owner.
int fixture_drop_count;
int fixture_live_count;
int fixture_call_count;
int fixture_attempt_count;
int fixture_fail_at;
int fixture_exit_calls;
int fixture_exit_drops;
int fixture_exit_live;
