// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

typedef char native_plan_root[sizeof(__BASE_FILE__)];

static int counter;

static inline int header_next(void) {
	return ++counter;
}

#define PLAN_VALUE(value) ((value) + 39)
