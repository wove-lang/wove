// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_NATIVE_POSITION_FIXTURE_H
#define WOVE_NATIVE_POSITION_FIXTURE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

static uint32_t fixture_calls;

// Reset the observable count before a computed-cursor expression.
static inline void fixture_reset(void) { fixture_calls = 0; }

// Observe how many actual native producers ran.
static inline uint32_t fixture_count(void) { return fixture_calls; }

// Return only actual element boundaries in the original bounded byte array.
static inline const unsigned char *fixture_cursor(const unsigned char *source, uint32_t length, uint32_t position) {
	++fixture_calls;
	// The missing sentinel exercises NULL independently of an empty window.
	if (position > length) { return NULL; }
	// A non-null empty window requires no arithmetic.
	return position == 0 ? source : source + position;
}

// Establish an actual always-written original-array cursor, including NULL.
static inline void fixture_output(const unsigned char *source, uint32_t length,
	const unsigned char **output, uint32_t position) {
	*output = fixture_cursor(source, length, position);
}

// Preserve the old cursor on the explicit no-write path.
static inline void fixture_maybe(const unsigned char *source, uint32_t length,
	const unsigned char **output, uint32_t position, bool write) {
	// Only the write branch carries the new original-window promise.
	if (write) { *output = fixture_cursor(source, length, position); }
}

// The native observer proves cursor identity without a copied input adapter.
static inline bool fixture_original(const unsigned char *source, uint32_t length,
	const unsigned char *cursor, uint32_t position) {
	(void)length;
	return cursor == (position == 0 ? source : source + position);
}
// This producer deliberately carries no interior metadata in its Wove declaration.
static inline const unsigned char *fixture_unmarked(const unsigned char *source, uint32_t length) {
	(void)length;
	return NULL == source ? NULL : source;
}

// Actual null bits from an opaque native producer do not certify a typed-null source fact.
static inline const unsigned char *fixture_unknown_null(const unsigned char *source, uint32_t length) {
	(void)source;
	(void)length;
	return NULL;
}

// Produce real native char elements without changing the array's element identity.
static inline char fixture_char_value(uint8_t value) { return (char)value; }

// Return an actual char-array boundary from its original checked string view.
static inline const char *fixture_char(const char *source, uint32_t position) { return source + position; }

// Grow the count after capture and choose a byte address inside the allocation.
static inline const void *fixture_match(const int32_t *source, uint32_t *count, uint32_t variant) {
	*count = 3;
	if (variant == 2) { return source + 2; }
	if (variant == 3) { return (const unsigned char *)source + 1; }
	return source + 1;
}
#endif
