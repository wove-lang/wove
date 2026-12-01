// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <sys/sem.h>
#include <stdint.h>

#ifdef TEST_MEMBER
// Read one selected native macro for the grouped Wove comparison.
static inline int fixture_integer(void) { return (int)TEST_MEMBER; }
#endif

#ifdef TEST_MEMBER
// Read one selected native macro for the grouped Wove comparison.
static inline key_t fixture_key(void) { return (key_t)TEST_MEMBER; }
#endif
