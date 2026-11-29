// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#define FIXTURE_OBSERVED_CALL(value) fixture_c_inline(value)

// Resolve the macro call in the one staged unit observed by this fixture.
int fixture_observed_use(void) {
    return FIXTURE_OBSERVED_CALL(40);
}
