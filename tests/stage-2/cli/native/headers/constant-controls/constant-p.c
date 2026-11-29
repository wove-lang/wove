// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// Deferring optimization of this helper changes the constant predicate's result.
__attribute__((const)) static int runtime_value(int value) { return value * 3 + 1; }
// The accepted proof must preserve the optimizer's original rejection.
int wgf0_main(void)
{
	int value = runtime_value(2);
	return __builtin_constant_p(value) ? 41 : 42;
}
