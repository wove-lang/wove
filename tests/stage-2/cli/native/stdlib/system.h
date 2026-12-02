// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_TEST_SYSTEM_H
#define WOVE_TEST_SYSTEM_H
#include <stdint.h>
#include <stdlib.h>

static uint32_t fixture_system_calls;

// Invoke a separate native reference and retain its original raw status.
static inline int fixture_system_reference(const char *command)
{
	int (*volatile reference)(const char *) = system;
	++fixture_system_calls;
	return reference(command);
}

// Require every fixed command and the availability query to reach the independent reference.
static inline int fixture_system_complete(uint32_t calls)
{
	return fixture_system_calls == calls;
}
#endif
