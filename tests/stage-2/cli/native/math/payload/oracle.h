// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <math.h>
#include <float.h>
#include <stdint.h>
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

_Static_assert(_Generic(&setpayloadl, int (*)(long double *, long double): 1, default: 0), "setpayloadl ABI");
_Static_assert(_Generic(&setpayloadsigl, int (*)(long double *, long double): 1, default: 0), "setpayloadsigl ABI");

// Supply both valid payloads and values the native API rejects.
static inline long double long_payload_value(int32_t index)
{
	const long double values[] = {0.0L, 37.0L, -1.0L, 1.5L, LDBL_MAX, HUGE_VALL, nanl("")};
	return values[index];
}

// Compare status and defined output through the already-covered const-pointer getter.
static inline bool long_payload_written(long double payload, const long double *actual, int32_t status, bool signaling)
{
	long double expected = 7.25L;
	int expected_status = signaling ? (setpayloadsigl)(&expected, payload) : (setpayloadl)(&expected, payload);
	if (status != expected_status) {
		return false;
	}
	if (status != 0) {
		return true;
	}
	bool result = isnan(*actual) && (getpayloadl)(actual) == (getpayloadl)(&expected);
#ifdef issignaling
	result = result && !!issignaling(*actual) == !!issignaling(expected);
#endif
	return result;
}
