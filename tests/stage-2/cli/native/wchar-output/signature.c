// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <stdio.h>
#include <wchar.h>
_Static_assert(__builtin_types_compatible_p(__typeof__(&fputws),
	int (*)(const wchar_t *, FILE *)), "fputws native prototype");
