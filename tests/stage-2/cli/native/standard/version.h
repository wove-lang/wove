// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

static unsigned int native_found_calls;
static unsigned int companion_calls;

// The selected C standard must expose the same declaration to the probe and build.
#if defined(WOVE_DIALECT_NATIVE) || \
    (defined(WOVE_DIALECT_C99) && __STDC_VERSION__ == 199901L) || \
    (defined(WOVE_DIALECT_C11) && __STDC_VERSION__ == 201112L) || \
    (defined(WOVE_DIALECT_C17) && __STDC_VERSION__ == 201710L) || \
    (defined(WOVE_DIALECT_C23) && __STDC_VERSION__ >= 202000L)
static inline int native_found(void)
{
	++native_found_calls;
	return 40;
}
#endif

// One selected declaration is available in every supported dialect.
static inline int companion(void)
{
	++companion_calls;
	return 2;
}

// Observe both selected native callees independently of their summed result.
static inline int native_calls_complete(void)
{
	return native_found_calls == 1 && companion_calls == 1;
}
