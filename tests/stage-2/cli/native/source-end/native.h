/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_TEST_SOURCE_END_H
#define WOVE_TEST_SOURCE_END_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { SOURCE_BOUND = 0x40000000, SOURCE_EXTRA = 2, SOURCE_EMPTY = 4, SOURCE_BINARY = 8, SOURCE_FAIL = 16 };
struct source_owner { const char *endpoint; };
static unsigned source_selectors;
static unsigned source_entries;
static unsigned source_drops;

/* Produce the bridge's distinct nominal native character without reinterpreting a Wove view. */
static inline char source_char(uint8_t value) {
	return (char)value;
}

/* Observe native entry, exactly-once selector effects and successful-object cleanup after Wove returns. */
static void source_report(void) {
	printf("entries=%u drops=%u selectors=%u\n", source_entries, source_drops, source_selectors);
	/* Publish the observation before a later exit handler can terminate the process. */
	fflush(stdout);
}

/* Keep the caller's full native flags and record each authored selector evaluation. */
static inline uint32_t source_flags(uint32_t flags) {
	/* Register one exit observer before a conditional call can fail validation. */
	if (source_selectors++ == 0 && atexit(source_report) != 0) {
		exit(95);
	}
	return flags;
}

/* Consume the native API's original half-open input or ordinary terminated input, as selected by flags. */
static inline int32_t source_init(struct source_owner *owner, const char *input, uint32_t flags) {
	++source_entries;
	/* Ordinary inputs retain the caller's independent extra bit through both validation branches. */
	if ((flags & (SOURCE_EMPTY | SOURCE_BINARY | SOURCE_FAIL)) == 0 && (flags & SOURCE_EXTRA) == 0) {
		return 100;
	}
	/* The bounded branch requires the original pointer pair, including valid empty and binary intervals. */
	if ((flags & SOURCE_BOUND) != 0) {
		size_t length = (flags & SOURCE_EMPTY) != 0 ? 0 : (flags & SOURCE_BINARY) != 0 ? 3 : 2;
		/* Equality with the prepared original endpoint detects any detached source copy. */
		if (owner->endpoint != input + length) {
			return 96;
		}
		const char expected[] = {'a', 0, 'b'};
		/* This native input contract explicitly permits embedded zero bytes. */
		if ((flags & SOURCE_BINARY) != 0 && memcmp(input, expected, sizeof expected) != 0) {
			return 97;
		}
		/* Ordinary bounded controls contain no terminator inside their two-byte Wove descriptor. */
		if (length == 2 && memcmp(input, "a+", length) != 0) {
			return 98;
		}
	} else {
		/* Flag-off never inspects the potentially unwritten endpoint member. */
		if (strcmp(input, "a+") != 0) {
			return 99;
		}
	}
	return (flags & SOURCE_FAIL) != 0 ? -1 : 0;
}

/* Successful initialization alone creates the one native destructor obligation. */
static inline void source_drop(struct source_owner *owner) {
	(void)owner;
	++source_drops;
}

#endif
