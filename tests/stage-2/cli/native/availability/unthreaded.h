// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

static unsigned int native_found_calls;
static unsigned int companion_calls;

// The default frontend flags and the private runtime must not alter this header.
#if !defined(_REENTRANT) && !defined(_XOPEN_SOURCE) && !defined(WVRT_RUNTIME_H)
static inline int native_found(void)
{
	++native_found_calls;
	return 40;
}
#endif

// This selection is present in both frontend configurations.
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
