// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// Make the address observable in a single numbered AST capture.
static int (*const fixture_diagnostic_address)(int) __attribute__((used)) = &fixture_uncertified;
