/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <stdint.h>
typedef struct { uint32_t value; } FixturePoint;
/* Supply an initialized native value through the declared ordinary bridge. */
static inline FixturePoint fixture_point(uint32_t value) {
	return (FixturePoint){value};
}
