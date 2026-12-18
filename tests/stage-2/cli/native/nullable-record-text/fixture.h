// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_NULLABLE_RECORD_TEXT_FIXTURE_H
#define WOVE_NULLABLE_RECORD_TEXT_FIXTURE_H

#include <stddef.h>
#include <stdint.h>

struct fixture_entry { uint32_t id; char *text; };

// Fill at most the declared bytes, independently of the caller's larger physical slice.
static inline int fixture_fill(int mode, struct fixture_entry *entry,
	unsigned char *buffer, size_t count, struct fixture_entry **result) {
	static char foreign[] = "foreign";
	// Failure deliberately leaves the caller's slot untouched.
	if (mode == 7) {
		return 34;
	}
	*result = NULL;
	// Successful absence publishes an actual null pointer.
	if (mode == 6) {
		return 0;
	}
	// An absent text pointer needs no readable byte, even when the declared extent is zero.
	if (mode == 10) {
		entry->id = 7;
		entry->text = NULL;
		*result = entry;
		return 0;
	}
	// The authored fixture needs four writable bytes and never writes beyond that count.
	if (count < 4) {
		return 34;
	}
	buffer[0] = 'a'; buffer[1] = 'b'; buffer[2] = 'c'; buffer[3] = 0;
	entry->id = 7;
	entry->text = (char *)buffer;
	// NULL is a present native record with an absent text value.
	if (mode == 1) {
		entry->text = NULL;
	}
	// A terminator at the beginning is a present empty value.
	if (mode == 2) {
		buffer[0] = 0;
	}
	// A later physical NUL outside count must not validate the in-bound prefix.
	if (mode == 3) {
		buffer[3] = 'd';
	}
	// One-past remains invalid even though the larger Wove allocation is readable there.
	if (mode == 4) {
		entry->text = (char *)buffer + count;
	}
	// Readable foreign storage still has no caller-backed extent authority.
	if (mode == 5) {
		entry->text = foreign;
	}
	// A physically valid earlier byte is outside the actual supplied subrange.
	if (mode == 8) {
		entry->text = (char *)buffer - 1;
	}
	// The final in-range NUL is a valid present empty interior view.
	if (mode == 9) {
		entry->text = (char *)buffer + 3;
	}
	*result = entry;
	return 0;
}

// A raw readonly native consumer receives the same original record after field validation.
static inline uint32_t fixture_id(const struct fixture_entry *entry) {
	return entry->id;
}

#endif
