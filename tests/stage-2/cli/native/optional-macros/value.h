// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#define KEEP (42)

#if defined(WRONG_OPTIONAL_KIND)
#define OPTIONAL_SAMPLE(value) ((float)(value))
#elif defined(ENABLE_OPTIONAL_VALUE)
static int reads;
static int named_reads;

// Reading the live expression evaluates the native call once.
static inline float sample_value(void) {
	++reads;
	return 42.0f;
}

// Observe the named macro identity and its underlying live expression together.
static inline int sample_reads(void) { return named_reads == reads ? reads : -1; }

#define OPTIONAL_SAMPLE_BASE (sample_value())
#define OPTIONAL_SAMPLE (++named_reads, OPTIONAL_SAMPLE_BASE)
#endif
