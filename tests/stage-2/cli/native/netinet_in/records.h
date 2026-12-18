// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <netinet/in.h>
#include <stdint.h>
#include <sys/socket.h>

// Observe exact stored values without binding a socket or interpreting host-order test data.
static inline _Bool addresses(const struct sockaddr *base, const struct sockaddr_in *v4,
                              const struct sockaddr_in6 *v6, const struct linger *linger)
{
	return base->sa_family == AF_INET && base->sa_data[0] == 42 &&
	       v4->sin_family == AF_INET && v4->sin_port == 123 && v4->sin_addr.s_addr == 7 &&
	       v6->sin6_family == AF_INET6 && v6->sin6_port == 123 && v6->sin6_flowinfo == 8 &&
	       IN6_IS_ADDR_LOOPBACK(&v6->sin6_addr) && v6->sin6_scope_id == 2 &&
	       linger->l_onoff == 1 && linger->l_linger == 17;
}

// Different interface and source values detect platform-specific member order errors.
static inline _Bool memberships(const struct ip_mreq *plain, const struct ip_mreqn *indexed,
                                const struct ip_mreq_source *source, const struct ipv6_mreq *v6)
{
	return plain->imr_multiaddr.s_addr == 7 && plain->imr_interface.s_addr == 9 &&
	       indexed->imr_address.s_addr == 9 && indexed->imr_ifindex == 3 &&
	       source->imr_sourceaddr.s_addr == 7 && source->imr_interface.s_addr == 9 &&
	       v6->ipv6mr_interface == 4 && IN6_IS_ADDR_LOOPBACK(&v6->ipv6mr_multiaddr);
}

// The last valid option byte is determined by the target's actual inline field.
static inline _Bool groups(const struct group_req *group, const struct group_source_req *source,
                           const struct in6_pktinfo *packet, const struct ip_opts *options, uint32_t count)
{
	return group->gr_interface == 5 && source->gsr_interface == 6 &&
	       packet->ipi6_ifindex == 10 && IN6_IS_ADDR_LOOPBACK(&packet->ipi6_addr) &&
	       options->ip_dst.s_addr == 7 && count == sizeof options->ip_opts &&
	       options->ip_opts[count - 1] == 42;
}

#if defined(__APPLE__)
// Observe the three independent, explicitly supplied length bytes.
static inline _Bool addresses_darwin(const struct sockaddr *base, const struct sockaddr_in *v4,
                                     const struct sockaddr_in6 *v6)
{
	return base->sa_len == 5 && v4->sin_len == 7 && v6->sin6_len == 9;
}
#elif defined(__linux__)
// Verify each native scalar in a caller-created record without sending credentials.
static inline _Bool check_ids(const struct ucred *ids)
{
	return ids->pid == 33 && ids->uid == 34 && ids->gid == 35;
}
#endif
