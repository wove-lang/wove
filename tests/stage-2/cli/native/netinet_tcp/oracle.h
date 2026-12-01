// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <netinet/tcp.h>

// Compare the selected public constants with their native header expressions.
static inline _Bool fixture_values(int value_0) { return value_0 == TCP_NODELAY; }

#ifdef TEST_MEMBER
// Read the selected optional TCP constant from its actual native header.
static inline int fixture_member(void) { return TEST_MEMBER; }
#endif
