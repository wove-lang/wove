// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_IPV6_OBJECT_ORACLE_H
#define WOVE_IPV6_OBJECT_ORACLE_H
#include "user.h"
#include <stdbool.h>
// A shared call loan must name the true libc objects, never copied aggregate temporaries.
static inline bool ipv6_original(const struct in6_addr *any, const struct in6_addr *loopback) {
 return any == &in6addr_any && loopback == &in6addr_loopback;
}
// Check the native aggregate ABI and original integer predicate results without projecting layout.
static inline bool ipv6_copies(struct in6_addr any, struct in6_addr loopback, int unspecified, int loop) {
 return IN6_IS_ADDR_UNSPECIFIED(&any) && !IN6_IS_ADDR_LOOPBACK(&any)
  && !IN6_IS_ADDR_UNSPECIFIED(&loopback) && IN6_IS_ADDR_LOOPBACK(&loopback)
  && unspecified == IN6_IS_ADDR_UNSPECIFIED(&in6addr_any)
  && loop == IN6_IS_ADDR_LOOPBACK(&in6addr_loopback);
}
#endif
