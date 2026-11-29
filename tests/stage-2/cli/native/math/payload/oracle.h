// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <math.h>
#include <stdbool.h>

// Create a finite long double for the native storage in the Wove fixture.
static inline long double finite_long(void)
{
	return 7.25L;
}

// Construct the NaNs in their final storage so a by-value copy cannot alter the payloads.
static inline bool seed_payloads(double *wide, float *narrow, long double *extended)
{
	return (setpayload)(wide, 37.0) == 0
		&& (setpayloadf)(narrow, 37.0f) == 0
		&& (setpayloadl)(extended, 37.0L) == 0;
}

// Compare Wove's results with direct C calls on independently initialized values.
static inline bool payloads_match(bool nan_sample, double wide, float narrow, long double extended)
{
	double wide_sample = 7.25;
	float narrow_sample = 7.25f;
	long double extended_sample = finite_long();
	if (nan_sample && !seed_payloads(&wide_sample, &narrow_sample, &extended_sample)) {
		return false;
	}
	const int expected = nan_sample ? 37 : -1;
	return wide == (getpayload)(&wide_sample) && wide == expected
		&& narrow == (getpayloadf)(&narrow_sample) && narrow == expected
		&& extended == (getpayloadl)(&extended_sample) && extended == expected;
}
