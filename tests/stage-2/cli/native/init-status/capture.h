/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */

#ifndef WOVE_FIXTURE_INIT_CAPTURE_H
#define WOVE_FIXTURE_INIT_CAPTURE_H
#include <stdint.h>

enum { fixture_base = __COUNTER__, FIXTURE_STABLE_STATUS = fixture_base + 2 };
#define FIXTURE_CONTEXT_STATUS __COUNTER__
typedef struct { int value; } fixture_result;
static int fixture_drops;

/* This fresh result owns no native allocation, so an undeclared return has no cleanup obligation. */
static inline int fixture_start(fixture_result *output) {
	output->value = 42;
	return FIXTURE_STABLE_STATUS;
}

/* Observe whether the same declared status activates identically at different call sites. */
static inline void fixture_drop(fixture_result *output) { (void)output; ++fixture_drops; }
/* Expose the exact number of scope drops to the Wove assertions. */
static inline int fixture_count(void) { return fixture_drops; }
/* Keep result assertions independent of any preceding system-header counter expansions. */
static inline int fixture_expected_status(void) { return FIXTURE_STABLE_STATUS; }
#endif
