// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// Keep an independently nonconstant body even when the aggregate main folds.
int wgf0_nonconstant(volatile int *value) { return *value; }
// A wrong member cannot disappear behind an aggregate success.
int wgf1_wrong(void) { return 41; }
// A separate correct body exercises multi-function lookup.
int wgf2_correct(void) { return 42; }
// This aggregate deliberately does not prove either of the rejected members.
int wgf3_main(void) { return 42; }
