// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
static unsigned conversions_calls;
// Count each evaluation of the converted operand.
static unsigned conversions_next(void) { conversions_calls++; return 42u; }
// Expose the observation without causing another operand evaluation.
static int conversions_count(void) { return (int)conversions_calls; }
