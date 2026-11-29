// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_FIXTURE_SHARED_SCALAR_REFERENCES_H
#define WOVE_FIXTURE_SHARED_SCALAR_REFERENCES_H

#include <stdint.h>

typedef uint64_t fixture_key;
typedef uint64_t fixture_other_key;

// Select a narrower native pointee for the negative alias prototype case.
#ifdef WOVE_FIXTURE_NARROW_KEY
typedef uint32_t fixture_key_input;
#else
typedef fixture_key fixture_key_input;
#endif

// Select the wrong width or access for the negative floating pointer cases.
#if defined(WOVE_FIXTURE_NARROW_FLOAT)
#define FIXTURE_FLOAT_POINTER const float *
#elif defined(WOVE_FIXTURE_WRITABLE_FLOAT)
#define FIXTURE_FLOAT_POINTER double *
#else
#define FIXTURE_FLOAT_POINTER const double *
#endif

// Two simultaneous shared loans of one place expose the same address.
static inline int32_t fixture_read(const fixture_key_input *left,
	const fixture_key_input *right, FIXTURE_FLOAT_POINTER number)
{
	return left == right && *left == (fixture_key_input)UINT64_C(4294967313)
		&& *number == 17.5 ? 42 : 1;
}

// An exclusive output conflicts with a simultaneous shared input to its place.
static inline int32_t fixture_overlap(const double *input, double *output)
{
	*output = *input;
	return 42;
}

#endif
