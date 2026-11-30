// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_BORROWED_TYPES_FIXTURE_H
#define WOVE_BORROWED_TYPES_FIXTURE_H

typedef struct FixtureResource { int value; } *FixtureOwner;

#if defined(FIXTURE_ANONYMOUS_ENUM)
typedef enum { fixture_item = 1 } FixtureDescriptor;
#elif defined(FIXTURE_ENUM)
typedef enum FixtureEnumeration { fixture_item = 1 } FixtureEnum;
typedef FixtureEnum FixtureEnumAlias;
typedef const FixtureEnumAlias FixtureDescriptor;
#elif defined(FIXTURE_POINTER)
typedef int *FixtureDescriptor;
#elif defined(FIXTURE_FLOAT)
typedef double FixtureDescriptor;
#elif defined(FIXTURE_RECORD)
typedef struct FixtureRecord { int value; } FixtureDescriptor;
#else
typedef unsigned long FixtureDescriptor;
#endif

// Supply an ordinary pointer-owner destructor without constructing any borrowed value.
static inline int fixture_drop(FixtureOwner owner)
{
	(void)owner;
	return 0;
}

// Deliberately disagree with the declared native owner to exercise the shared destructor assertion.
static inline int fixture_wrong_drop(int owner)
{
	(void)owner;
	return 0;
}

// Supply a valid native factory declaration; this checkpoint must reject its Wove value route before emission.
static inline FixtureDescriptor fixture_create(FixtureOwner owner)
{
	(void)owner;
	return (FixtureDescriptor){0};
}

// Keep the native consumer valid while descriptor parameters remain closed in Wove.
static inline int fixture_read(FixtureDescriptor descriptor)
{
	(void)descriptor;
	return 42;
}

#endif
