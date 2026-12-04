// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

static unsigned int native_found_calls;
static unsigned int companion_calls;

// Verify the runtime header is visible through the private staging include path.
#if !__has_include("wove_runtime.h")
#error "the private staging directory must provide wove_runtime.h"
#endif

static inline int native_found(void)
{
	++native_found_calls;
	return 40;
}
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
