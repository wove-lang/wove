// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#define MAYBE(value) ((value) + 1)

static unsigned int maybe_other_reads;
#define MAYBE_OTHER (++maybe_other_reads, 42)

// Only the selected object-like macro should be read once.
static inline int optional_other_complete(void)
{
	return maybe_other_reads == 1;
}
