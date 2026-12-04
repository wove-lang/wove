// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_ADDRESS_ORACLE_H
#define WOVE_ADDRESS_ORACLE_H
#include "user.h"
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
static int (*volatile addr_native_parse)(int, const char *, void *) = inet_pton;
static const char *(*volatile addr_native_format)(int, const void *, char *, socklen_t) = inet_ntop;
static int (*volatile addr_native_aton)(const char *, struct in_addr *) = inet_aton;
static in_addr_t (*volatile addr_native_network)(const char *) = inet_network;
static struct in_addr (*volatile addr_native_makeaddr)(in_addr_t, in_addr_t) = inet_makeaddr;
static char *(*volatile addr_native_ntoa)(struct in_addr) = inet_ntoa;
static in_addr_t (*volatile addr_native_netof)(struct in_addr) = inet_netof;
static in_addr_t (*volatile addr_native_lnaof)(struct in_addr) = inet_lnaof;
// Compare legacy native value arguments/results without substituting a pointer ABI.
static inline bool addr_classful(const struct in_addr *address, in_addr_t network, in_addr_t host, const struct in_addr *rebuilt) {
 struct in_addr expected = addr_native_makeaddr(addr_native_netof(*address), addr_native_lnaof(*address));
 return network == addr_native_netof(*address) && host == addr_native_lnaof(*address) && rebuilt->s_addr == expected.s_addr;
}
// Deliberately reuse static native text; the Wove snapshot must already be independent.
static inline bool addr_ntoa_overwrite(void) {
 struct in_addr different;
 if (addr_native_parse(AF_INET, "203.0.113.99", &different) != 1) return false;
 return addr_native_ntoa(different) != NULL;
}
// Initialize the live native Char view including its suffix guard.
static inline void addr_fill(char *output, uint32_t count) { memset(output, 0x5a, count); }
// Read only the suffix excluded by the supplied native capacity.
static inline bool addr_guard(const char *output, uint32_t count, socklen_t capacity) {
 if (capacity > count) return false;
 for (uint32_t i = capacity; i < count; ++i) if ((unsigned char)output[i] != 0x5a) return false;
 return true;
}
// Independently call the selected IPv4 parser and inspect output only on success.
static inline bool addr_parse4(int legacy, const char *text, const struct in_addr *actual, int status, int actual_errno) {
 struct in_addr expected = {0};
 errno = EDOM;
 int reference = legacy ? addr_native_aton(text, &expected) : addr_native_parse(AF_INET, text, &expected);
 int expected_errno = errno;
 return status == reference && actual_errno == expected_errno && (reference <= 0 || actual->s_addr == expected.s_addr);
}
// Compare the native IPv6 field rather than padding, a guessed object size or a Wove byte projection.
static inline bool addr_parse6(const char *text, const struct in6_addr *actual, int status, int actual_errno) {
 struct in6_addr expected = {0};
 errno = EDOM;
 int reference = addr_native_parse(AF_INET6, text, &expected);
 int expected_errno = errno;
 return status == reference && actual_errno == expected_errno && (reference != 1 || memcmp(actual->s6_addr, expected.s6_addr, sizeof(expected.s6_addr)) == 0);
}
// Preserve the legacy parser's native scalar and errno without interpreting classful notation in Wove.
static inline bool addr_network(const char *text, in_addr_t actual, int actual_errno) {
 errno = EDOM;
 in_addr_t expected = addr_native_network(text);
 int expected_errno = errno;
 return actual == expected && actual_errno == expected_errno;
}
// Compare the complete native record result through its defined scalar member.
static inline bool addr_makeaddr(const struct in_addr *actual, in_addr_t network, in_addr_t host) {
 struct in_addr expected = addr_native_makeaddr(network, host);
 return actual->s_addr == expected.s_addr;
}
// Determine the exact successful formatting capacity from libc, without a fixture magic length.
static inline uint32_t addr_required4(const struct in_addr *address) {
 char text[INET_ADDRSTRLEN];
 return addr_native_format(AF_INET, address, text, sizeof(text)) ? (uint32_t)strlen(text) + 1 : 0;
}
// Obtain the IPv6 capacity from the native formatter and native header buffer bound.
static inline uint32_t addr_required6(const struct in6_addr *address) {
 char text[INET6_ADDRSTRLEN];
 return addr_native_format(AF_INET6, address, text, sizeof(text)) ? (uint32_t)strlen(text) + 1 : 0;
}
// Compare presence and errno; failed native output is deliberately unread.
static inline bool addr_presence4(const struct in_addr *address, socklen_t capacity, bool absent, int actual_errno) {
 char text[INET_ADDRSTRLEN];
 errno = EDOM;
 const char *expected = addr_native_format(AF_INET, address, text, capacity);
 int expected_errno = errno;
 return absent == (expected == NULL) && actual_errno == expected_errno;
}
// Keep the IPv6 failure comparison independent of the Wove result or backing buffer.
static inline bool addr_presence6(const struct in6_addr *address, socklen_t capacity, bool absent, int actual_errno) {
 char text[INET6_ADDRSTRLEN];
 errno = EDOM;
 const char *expected = addr_native_format(AF_INET6, address, text, capacity);
 int expected_errno = errno;
 return absent == (expected == NULL) && actual_errno == expected_errno;
}
// A copied IPv4 result must still match after the original Char backing has been erased.
static inline bool addr_text4(const struct in_addr *address, const void *actual, uint32_t count) {
 char expected[INET_ADDRSTRLEN];
 if (!addr_native_format(AF_INET, address, expected, sizeof(expected))) return false;
 return count == strlen(expected) && memcmp(actual, expected, count) == 0;
}
// A copied IPv6 result also survives buffer reuse without exposing an interior pointer.
static inline bool addr_text6(const struct in6_addr *address, const void *actual, uint32_t count) {
 char expected[INET6_ADDRSTRLEN];
 if (!addr_native_format(AF_INET6, address, expected, sizeof(expected))) return false;
 return count == strlen(expected) && memcmp(actual, expected, count) == 0;
}
// Hold every native predicate to its exact C result on the same complete native value.
static inline bool addr_predicates(const struct in6_addr *address, const int32_t *actual, uint32_t count) {
 const int expected[] = {
  IN6_IS_ADDR_UNSPECIFIED(address), IN6_IS_ADDR_LOOPBACK(address), IN6_IS_ADDR_MULTICAST(address),
  IN6_IS_ADDR_LINKLOCAL(address), IN6_IS_ADDR_SITELOCAL(address), IN6_IS_ADDR_V4MAPPED(address),
  IN6_IS_ADDR_V4COMPAT(address), IN6_IS_ADDR_MC_NODELOCAL(address), IN6_IS_ADDR_MC_LINKLOCAL(address),
  IN6_IS_ADDR_MC_SITELOCAL(address), IN6_IS_ADDR_MC_ORGLOCAL(address), IN6_IS_ADDR_MC_GLOBAL(address)
 };
 if (count != sizeof(expected) / sizeof(expected[0])) return false;
 for (uint32_t i = 0; i < count; ++i) if (actual[i] != expected[i]) return false;
 return true;
}
// Equality compares both identical and distinct complete addresses through the native macro.
static inline bool addr_equal(const struct in6_addr *left, const struct in6_addr *right, int actual) {
 return actual == IN6_ARE_ADDR_EQUAL(left, right);
}
#endif
