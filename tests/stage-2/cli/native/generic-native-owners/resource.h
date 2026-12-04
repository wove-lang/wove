/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_GENERIC_RESOURCE_H
#define WOVE_GENERIC_RESOURCE_H
#include "resource_base.h"
#include <stdint.h>
#include <stdlib.h>

typedef struct generic_plain { uint32_t value; } generic_plain;

static uint32_t generic_events[64];
static uint32_t generic_event_total;
static uint32_t generic_first[32];
static uint32_t generic_second[32];

/* Retain the exact original handle identity before the declared destructor runs. */
static inline int generic_drop_first(fixture_resource *resource) {
	/* Null handles have no owned resource or ledger event. */
	if (resource != NULL) {
		uint32_t identity = fixture_identity(resource);
		/* Fixture identities and event capacity are checked before every ledger write. */
		if (identity >= 32 || generic_event_total >= 64) abort();
		generic_first[identity]++;
		generic_events[generic_event_total++] = identity;
	}
	return fixture_drop(resource);
}

/* A second nominal owner deliberately uses the same C spelling and a different destructor. */
static inline int generic_drop_second(fixture_resource *resource) {
	/* The separate contract must remain observable after generic substitution. */
	if (resource != NULL) {
		uint32_t identity = fixture_identity(resource);
		/* Keep the exact resource ledger bounded independently of compiler behavior. */
		if (identity >= 32 || generic_event_total >= 64) abort();
		generic_second[identity]++;
		generic_events[generic_event_total++] = UINT32_C(256) + identity;
	}
	return fixture_drop(resource);
}

/* Report how many actual destructor invocations have occurred. */
static inline uint32_t generic_event_count(void) { return generic_event_total; }

/* Read one already recorded event without trusting generated indexing. */
static inline uint32_t generic_event(uint32_t index) {
	/* An invalid query must fail independently of an expected ledger mismatch. */
	if (index >= generic_event_total) abort();
	return generic_events[index];
}

/* Report the first contract's exact per-resource destructor count. */
static inline uint32_t generic_first_drops(uint32_t identity) {
	/* Guard the native oracle's own table access. */
	if (identity >= 32) abort();
	return generic_first[identity];
}

/* Report the second contract's exact per-resource destructor count. */
static inline uint32_t generic_second_drops(uint32_t identity) {
	/* Keep invalid fixture queries distinct from an ownership result. */
	if (identity >= 32) abort();
	return generic_second[identity];
}
#endif
