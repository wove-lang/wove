// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include "headers/native-ordinary-macros.h"
#include <stdlib.h>

// Terminate the C consumer with the value supplied by the Wove unit.
void fixture_stop(int code) {
	_Exit(code);
}
