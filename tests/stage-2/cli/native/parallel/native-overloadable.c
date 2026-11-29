// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#define FIXTURE_OUT_OF_LINE
#include "native-overloadable.h"

int fixture_overload(int value) FIXTURE_OVERLOADABLE {
	return value;
}

int fixture_overload(unsigned int value) FIXTURE_OVERLOADABLE {
	return (int)value + 2;
}

int fixture_apply(int (*callback)(unsigned int), unsigned int value) {
	return callback(value);
}

int fixture_forward(int value) {
	return fixture_overload(value);
}

int fixture_forward_address(unsigned int value) {
	return fixture_apply(&fixture_overload, value);
}
