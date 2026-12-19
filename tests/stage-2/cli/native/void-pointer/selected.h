// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stdint.h>

enum { BASE = 1, WIDE = 2, SMALL = 3, NONE = 4 };
struct base { int32_t n; };
struct wide { int64_t n; };
struct small { uint8_t n; };

// The command selects which original caller object is writable.
static inline int32_t select_record(int command, struct base *value)
{
	// An absent record must reach the native function unchanged.
	if (command == NONE) {
		return value == 0 ? 0 : -1;
	}
	// Preserve the complete wide value through the nominal pointer conversion.
	if (command == WIDE) {
		((struct wide *)value)->n = INT64_C(4294967338);
		return 7;
	}
	value->n = 42;
	return 0;
}
