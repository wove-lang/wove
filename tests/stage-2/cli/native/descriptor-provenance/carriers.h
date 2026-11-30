// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_DESCRIPTOR_PROVENANCE_FIXTURE_H
#define WOVE_DESCRIPTOR_PROVENANCE_FIXTURE_H

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

typedef struct fixture_owner { int value; } *fixture_owner_t;
// Preserve a wide high bit, a negative carrier, or a qualified typedef without surrogate conversions.
#if defined(FIXTURE_SMALL_QUALIFIED)
typedef const uint8_t fixture_descriptor_t;
#define FIXTURE_DESCRIPTOR_VALUE ((fixture_descriptor_t)234)
#elif defined(FIXTURE_WIDE)
__extension__ typedef unsigned __int128 fixture_descriptor_t;
#define FIXTURE_DESCRIPTOR_VALUE (((fixture_descriptor_t)1 << 100) | 42)
#elif defined(FIXTURE_SIGNED)
typedef int64_t fixture_descriptor_t;
#define FIXTURE_DESCRIPTOR_VALUE (INT64_MIN + 42)
#else
typedef const uint64_t fixture_descriptor_t;
#define FIXTURE_DESCRIPTOR_VALUE (UINT64_C(0x800000000000002a))
#endif
static int fixture_owner_count;
static int fixture_lookup_count;

// Create the backing allocation used by the descriptor's author-supplied loan contract.
static inline fixture_owner_t fixture_owner_new(int value) {
	fixture_owner_t owner = malloc(sizeof *owner);
	// A failed construction owns no allocation and permits explicit optional absence in Wove.
	if (owner != NULL) { owner->value = value; ++fixture_owner_count; }
	return owner;
}

// Drop precisely one live Owner; borrowed descriptor bits have no destructor.
static inline int fixture_owner_drop(fixture_owner_t owner) {
	free(owner);
	--fixture_owner_count;
	return 0;
}

// Return the exact native carrier once, reserving zero for an absent result.
static inline fixture_descriptor_t fixture_descriptor(fixture_owner_t owner, bool available) {
	(void)owner;
	++fixture_lookup_count;
	return available ? FIXTURE_DESCRIPTOR_VALUE : (fixture_descriptor_t)0;
}

// Read the borrowed allocation only while the original Owner remains live.
static inline int fixture_descriptor_read(fixture_descriptor_t descriptor) {
	return descriptor == FIXTURE_DESCRIPTOR_VALUE ? 42 : -1;
}

// Check the explicit owner pairing independently of Wove's compile-time proof.
static inline int fixture_descriptor_pair(fixture_descriptor_t descriptor, fixture_owner_t owner) {
	(void)owner;
	return descriptor == FIXTURE_DESCRIPTOR_VALUE ? fixture_descriptor_read(descriptor) : -1;
}

// Exercise the existing exclusive Owner access and its overlap checks.
static inline int fixture_owner_update(fixture_owner_t owner) {
	return ++owner->value;
}

// Observe lexical cleanup without reading any dead descriptor.
static inline int fixture_owners_live(void) { return fixture_owner_count; }

// Prove that origin tracing and optional adaptation do not repeat a native factory call.
static inline int fixture_lookups(void) { return fixture_lookup_count; }

#endif
