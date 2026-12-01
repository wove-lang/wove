// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <sched.h>
#include <stdint.h>

// Compare the native scheduler's policy limits without changing any process scheduling state.
static inline _Bool fixture_limits(int minimum, int maximum) { return minimum == sched_get_priority_min(SCHED_OTHER) && maximum == sched_get_priority_max(SCHED_OTHER); }

#ifdef TEST_MEMBER
// Read one selected native macro for the grouped Wove comparison.
static inline int fixture_integer(void) { return (int)TEST_MEMBER; }
#endif
