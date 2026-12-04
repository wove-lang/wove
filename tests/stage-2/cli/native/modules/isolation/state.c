/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */

#include "state.h"

static uint32_t fixture_counter;

/* Both bridge functions use the state owned only by this implementation file. */
void fixture_increment(void) {
	++fixture_counter;
}

/* Read the same private counter regardless of generated compilation grouping. */
uint32_t fixture_read(void) {
	return fixture_counter;
}
