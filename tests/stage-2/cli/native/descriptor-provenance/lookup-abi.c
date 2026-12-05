// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

// Internal module headers use the compilation unit's linkage and runtime context.
#define WOVE_MODULE_FUNCTION
#include "wove_runtime.h"

#include "fixture.h"
#include WOVE_LOOKUP_HEADER

_Static_assert(_Generic(&WOVE_LOOKUP_SYMBOL,
	fixture_descriptor_t (*)(fixture_owner_t): 1,
	default: 0), "lookup must retain its exact native carrier ABI");
