// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// A source suffix cannot stand in for the independently requested function.
int wgf0_unrelated_constant_case_0(void) { return 42; }
// Aggregate success must not hide the absent member function.
int wgf1_main(void) { return 42; }
