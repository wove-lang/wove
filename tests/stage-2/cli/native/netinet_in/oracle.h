// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <netinet/in.h>
#include <stdint.h>

// Supply the native address boundary without a Wove width substitution.
static inline in_addr_t fixture_boundary_address(void) { return (in_addr_t)-1; }
// Supply the native port boundary without a Wove width substitution.
static inline in_port_t fixture_port(void) { return (in_port_t)-1; }
// Check the address boundary after its Wove round trip.
static inline _Bool check_address(in_addr_t value) { return value == (in_addr_t)-1; }
// Check the port boundary after its Wove round trip.
static inline _Bool check_port(in_port_t value) { return value == (in_port_t)-1; }

#ifdef TEST_MEMBER
// Read one selected native macro for the grouped Wove comparison.
static inline int fixture_integer(void) { return (int)TEST_MEMBER; }
#endif

#ifdef TEST_MEMBER
// Read one selected native macro for the grouped Wove comparison.
static inline in_addr_t fixture_address(void) { return (in_addr_t)TEST_MEMBER; }
#endif
