/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_NATIVE_MEMBER_BOUNDARY_H
#define WOVE_NATIVE_MEMBER_BOUNDARY_H
#ifndef FIXTURE_MEMBER_BOUND
#define FIXTURE_MEMBER_BOUND 1
#endif
typedef struct FixtureBoundaryRecord {
	int marker;
 unsigned char bytes[FIXTURE_MEMBER_BOUND];
} FixtureBoundaryRecord;
#endif
