// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

static unsigned int direct_reads;
static unsigned int alias_reads;
static unsigned int conditional_reads;
static unsigned int increment_calls;

#define DIRECT (++direct_reads, (6 + 7))
#define ALIAS (++alias_reads, DIRECT)
#ifdef ENABLE_OPTIONAL_MACRO
#define CONDITIONAL (++conditional_reads, ALIAS + 2)
#endif

// Optional functions can share the provider with optional macros.
static inline int increment(void) { ++increment_calls; return 1; }

// Nested alias counts distinguish one original read of each selected macro.
static inline int optional_macro_complete(void)
{
	return direct_reads == 3 && alias_reads == 2 && conditional_reads == 1 && increment_calls == 1;
}
