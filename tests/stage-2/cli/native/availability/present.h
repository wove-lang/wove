// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

static unsigned int native_found_calls;
static unsigned int companion_calls;

#ifdef ENABLE_NATIVE
// Use the original native spelling for the renamed Wove function.
static inline int native_found(void)
{
	++native_found_calls;
	return 40;
}
#endif

// The second optional selection uses the same header observation.
static inline int companion(void)
{
	++companion_calls;
	return 2;
}

// Require both original optional callees to be observed exactly once.
static inline int native_calls_complete(void)
{
	return native_found_calls == 1 && companion_calls == 1;
}
