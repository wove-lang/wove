// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

typedef void *fixture_handle;

static inline int fixture_drop(fixture_handle handle) {
	(void)handle;
	return 0;
}
