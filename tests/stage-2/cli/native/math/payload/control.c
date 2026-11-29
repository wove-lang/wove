// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include "oracle.h"

// Run the payload oracle without Wove to distinguish native and emulator behavior.
int main(void)
{
	double wide = 7.25;
	float narrow = 7.25f;
	long double extended = finite_long();
	if (!payloads_match(false, getpayload(&wide), getpayloadf(&narrow), getpayloadl(&extended))) {
		return 1;
	}
	if (!seed_payloads(&wide, &narrow, &extended)) {
		return 2;
	}
	if (!payloads_match(true, getpayload(&wide), getpayloadf(&narrow), getpayloadl(&extended))) {
		return 3;
	}
	for (int32_t index = 0; index < 7; ++index) {
		long double payload = long_payload_value(index);
		long double output = finite_long();
		int quiet = setpayloadl(&output, payload);
		if (!long_payload_written(payload, &output, quiet, false)) {
			return 4;
		}
		int signal = setpayloadsigl(&output, payload);
		if (!long_payload_written(payload, &output, signal, true)) {
			return 5;
		}
	}
	return 42;
}
