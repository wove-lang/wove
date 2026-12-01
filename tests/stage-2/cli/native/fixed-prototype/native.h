// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#if defined(WOVE_UNPROTOTYPED_WIDE)
long long native_wide();
#else
// Preserve both ordered operands through the native C function.
static inline long long native_wide(long first, long long second)
{
	return first * 17L + second;
}
#endif

#if defined(WOVE_UNPROTOTYPED_ZERO)
long native_zero();
#else
// An explicit zero-argument prototype also satisfies the contract.
static inline long native_zero(void)
{
	return 104L;
}
#endif

// Forward through ordinary preprocessing while preserving both evaluated operands.
#define native_wide(first, second) (native_wide)((first), (second))
