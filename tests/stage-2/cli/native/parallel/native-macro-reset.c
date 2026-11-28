// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// Supply the function whose original name is restored by the reset.
int fixture_reset_value(int value) {
	return value + 2;
}

// Keep an observable result for a preexisting or restored macro alias.
int fixture_initial_value(int value) {
	return value - 33;
}
