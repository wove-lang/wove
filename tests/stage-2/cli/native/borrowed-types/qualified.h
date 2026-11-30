// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_BORROWED_QUALIFIED_FIXTURE_H
#define WOVE_BORROWED_QUALIFIED_FIXTURE_H

typedef struct FixtureResource { int value; } *FixtureOwner;
typedef const volatile unsigned long FixtureDescriptor;

// Keep the owner contract valid independently of the descriptor's native qualifiers.
static inline int fixture_drop(FixtureOwner owner)
{
	(void)owner;
	return 0;
}

#endif
