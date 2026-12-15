/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef AUDIT_PACKET_UNITS_H
#define AUDIT_PACKET_UNITS_H
#include <stddef.h>
#include <stdint.h>
typedef size_t packet_units;
typedef size_t other_packet_units;
static inline int32_t record_units(packet_units units) { return units == 1 ? 42 : 7; }
static inline int32_t record_number(uint32_t units) { return units == 1 ? 42 : 7; }
#endif
