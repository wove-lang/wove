// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
// A native function call is not a file-scope array bound.
static inline unsigned fixture_count(void) { return 4; }
#define FIXTURE_COUNT fixture_count()
