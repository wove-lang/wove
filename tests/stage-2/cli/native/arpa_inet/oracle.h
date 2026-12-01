// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <arpa/inet.h>
#include <stdint.h>

// Compare the parsed address with the native header result for the same stable input.
static inline _Bool fixture_addr(in_addr_t address) { return address == inet_addr("127.0.0.1"); }
// Check the exact native 32-bit network-order expression.
static inline _Bool fixture_word(uint32_t value) { return value == htonl(UINT32_C(0x01020304)); }
// Check the exact native 16-bit network-order expression.
static inline _Bool fixture_half(uint16_t value) { return value == htons(UINT16_C(0x0102)); }
