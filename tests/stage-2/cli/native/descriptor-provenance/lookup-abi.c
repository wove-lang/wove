// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include "fixture.h"
#include ".wovec-cache/default/out/bin/main.c"

_Static_assert(_Generic(&WOVE_LOOKUP_SYMBOL,
	fixture_descriptor_t (*)(fixture_owner_t): 1,
	default: 0), "lookup must retain its exact native carrier ABI");
