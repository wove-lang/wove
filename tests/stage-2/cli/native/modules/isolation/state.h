/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */

#ifndef FIXTURE_STATE_H
#define FIXTURE_STATE_H
#include <stdint.h>

static uint32_t fixture_counter;

/* Change only the static state belonging to this native translation unit. */
static inline void fixture_increment(void) { ++fixture_counter; }

/* Observe the state belonging to the other bridge provider's translation unit. */
static inline uint32_t fixture_read(void) { return fixture_counter; }
#endif
