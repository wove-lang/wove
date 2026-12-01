// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_NATIVE_RESULT_FIXTURE_H
#define WOVE_NATIVE_RESULT_FIXTURE_H

#include <stdint.h>

typedef struct { int32_t first, second; } Pair;
typedef struct { int32_t first, second; } OtherPair;
typedef struct Incomplete Incomplete;

Incomplete get_incomplete(void);

// Return both integers by value from their native function.
static inline Pair get_pair(int32_t first, int32_t second)
{
	return (Pair){first, second};
}

// Forward normally while retaining both fields supplied by the Wove caller.
#define get_pair(first, second) (get_pair)((first), (second))

#endif
