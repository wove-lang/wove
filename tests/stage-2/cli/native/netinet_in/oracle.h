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

// Keep native address constants in their declared scalar type.
static inline _Bool fixture_addresses(in_addr_t any_address, in_addr_t broadcast, in_addr_t loopback)
{
	return any_address == INADDR_ANY && broadcast == INADDR_BROADCAST && loopback == INADDR_LOOPBACK;
}

// Report the position of a mismatched protocol or address buffer constant.
static inline int32_t fixture_constants(const int32_t *values)
{
	static const int32_t expected[] = {
		IPPROTO_IP, IPPROTO_ICMP, IPPROTO_TCP, IPPROTO_UDP, IPPROTO_IPV6, IPPROTO_ICMPV6,
		IPPROTO_RAW, IPV6_V6ONLY, IPV6_JOIN_GROUP,
		INET_ADDRSTRLEN, INET6_ADDRSTRLEN
	};
	// Check the complete array passed by the bundled fixture.
	for (int32_t i = 0; i < 11; ++i) {
		if (values[i] != expected[i]) return i + 1;
	}
	return 0;
}
