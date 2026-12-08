// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include "native.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>
static int32_t calls;
static uint64_t foreign;

// Check independent prepared byte objects and expose the requested valid or malformed result.
const void *fixture_bytes(const char *before, int32_t guard, const char *text,
	const char *after, int32_t mode, char **end) {
	++calls;
	// Equal source views still require distinct live staging regions, including empty inputs.
	if (guard != 42 || before == text || text == after || before == after) { _Exit(90); }
	const size_t length = strlen(text);
	// End-outs are independently checked even when the returned pointer is absent.
	if (end != NULL) { *end = (char *)text + length + (mode == 8); }
	errno = EDOM;
	// Each malformed address is legal to form and never dereferenced by the adapter.
	switch (mode) {
		case 0: case 8: return NULL;
		case 1: return text;
		case 2: return text + length;
		case 3: return text + (length != 0);
		case 4: return before;
		case 5: return after;
		case 6: return &foreign;
		case 7: return text + length + 1;
		default: _Exit(91);
	}
}

// A known original source address is not authority over a different prepared copy.
const void *fixture_raw(const char *prepared, const char *raw) {
	// Both pointers remain live but belong to different objects.
	if (prepared == raw) { _Exit(92); }
	return raw;
}

// Retain the native call's errno through result conversion and all scratch cleanup.
bool fixture_errno_ok(void) { return errno == EDOM; }

// Count native invocations without relying on inline-header state or emitted source.
int32_t fixture_calls(void) { return calls; }

// Return one typed input's address while keeping both differently sized copies live.
static const void *typed_position(const uint16_t *units, int32_t guard,
	const uint64_t *words, int32_t mode, uint16_t **first, uint64_t **second, bool wide) {
	++calls;
	// The fixed native-only operand does not shift either Wove formal association.
	if (guard != 42 || (const void *)units == (const void *)words) { _Exit(93); }
	size_t unit_length = 0, word_length = 0;
	// The existing argument adapter appends one zero in each exact element type.
	while (units[unit_length] != 0) { ++unit_length; }
	// Count wide elements rather than bytes or a hardcoded wchar_t width.
	while (words[word_length] != 0) { ++word_length; }
	// Both output associations must be projected before any input is released.
	if (first != NULL) { *first = (uint16_t *)units + unit_length; }
	// Mode eight gives a valid result but an invalid second end-out.
	if (second != NULL) { *second = (uint64_t *)words + word_length + (mode == 8); }
	const void *base = wide ? (const void *)words : (const void *)units;
	const size_t length = wide ? word_length : unit_length;
	const size_t width = wide ? sizeof *words : sizeof *units;
	errno = EDOM;
	// Byte arithmetic forms aligned, unaligned and one-past addresses without invalid pointer subtraction.
	switch (mode) {
		case 0: return NULL;
		case 1: case 8: return base;
		case 2: return (const unsigned char *)base + length * width;
		case 3: return (const unsigned char *)base + (length != 0) * width;
		case 4: return wide ? (const void *)units : (const void *)words;
		case 5: return (const unsigned char *)base + 1;
		case 6: return (const unsigned char *)base + (length + 1) * width;
		case 7: return &foreign;
		default: _Exit(94);
	}
}

// Select the first native element input through the ordinary fixed prototype.
const void *fixture_units(const uint16_t *units, int32_t guard, const uint64_t *words,
	int32_t mode, uint16_t **first, uint64_t **second) {
	return typed_position(units, guard, words, mode, first, second, false);
}

// Select the second native element input without confusing its width or Wove ordinal.
const void *fixture_words(const uint16_t *units, int32_t guard, const uint64_t *words,
	int32_t mode, uint16_t **first, uint64_t **second) {
	return typed_position(units, guard, words, mode, first, second, true);
}

// A normalized generic optional result retains the same native pointer transport.
const void *fixture_generic_bytes(const char *text) {
	++calls;
	errno = EDOM;
	return text;
}
