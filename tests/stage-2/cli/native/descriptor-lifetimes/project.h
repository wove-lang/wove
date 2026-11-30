// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_DESCRIPTOR_LIFETIME_PROJECT_H
#define WOVE_DESCRIPTOR_LIFETIME_PROJECT_H

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

typedef struct fixture_owner {
	int value;
} *fixture_owner_t;
typedef uintptr_t fixture_descriptor_t;

static int fixture_owner_count;

// Allocate a resource whose integer-carried descriptor points into its storage.
static inline fixture_owner_t fixture_owner_new(int value)
{
	fixture_owner_t owner = malloc(sizeof *owner);
	if (owner != NULL) {
		owner->value = value;
		++fixture_owner_count;
	}
	return owner;
}

// Release the resource without treating a copied descriptor as another owner.
static inline int fixture_owner_drop(fixture_owner_t owner)
{
	free(owner);
	--fixture_owner_count;
	return 0;
}

// Borrow storage through the exact native integer carrier, preserving zero for absence.
static inline fixture_descriptor_t fixture_descriptor(fixture_owner_t owner, bool available)
{
	return owner == NULL || !available ? (fixture_descriptor_t)0 : (fixture_descriptor_t)&owner->value;
}

// Compare absence in the native typedef without converting its carrier in Wove.
static inline bool fixture_descriptor_absent(fixture_descriptor_t descriptor)
{
	return descriptor == (fixture_descriptor_t)0;
}

// Read only while the original owner is live; unsafe controls never execute this call.
static inline int fixture_descriptor_read(fixture_descriptor_t descriptor)
{
	return *(const int *)descriptor;
}

// Observe lexical cleanup independently of the integer descriptor's copied bits.
static inline int fixture_owners_live(void)
{
	return fixture_owner_count;
}

#endif
