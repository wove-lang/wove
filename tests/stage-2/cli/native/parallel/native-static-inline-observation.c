// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#define FIXTURE_OBSERVED_STATIC_CALL(value) fixture_static_inline(value)

// Exercise a reference in the last numbered unit's complete AST.
int fixture_observed_static_use(void) {
    return FIXTURE_OBSERVED_STATIC_CALL(40);
}
