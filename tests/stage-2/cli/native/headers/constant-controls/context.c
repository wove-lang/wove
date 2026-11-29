// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// The full runtime prefix brings math.h into this exact preprocessing context.
int wgf0_main(void)
{
#ifdef HUGE_VAL
	return 41;
#else
	return 42;
#endif
}
