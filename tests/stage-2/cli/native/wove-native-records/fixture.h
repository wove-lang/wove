// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_FIXTURE_WOVE_NATIVE_RECORDS_H
#define WOVE_FIXTURE_WOVE_NATIVE_RECORDS_H

#include <stdint.h>
#include <stddef.h>

typedef uint64_t fixture_count;
typedef struct fixture_record {
	_Alignas(64) unsigned char hidden[81];
	int32_t number;
	fixture_count count;
	unsigned char bytes[4];
} fixture_record;

static fixture_record *fixture_original;
static int32_t fixture_steps;

// Remember the actual complete caller object, including its hidden storage.
static inline int32_t fixture_prime(fixture_record *record) {
	if ((uintptr_t)record % _Alignof(fixture_record) || record->hidden[80] != 0)
		return 1;
	fixture_original = record;
	fixture_steps = 0;
	record->hidden[80] = 173;
	record->count = UINT64_C(4294967297);
	record->number = 1;
	return 0;
}

// Every helper must mutate the same aligned object rather than a record copy.
static inline int32_t fixture_add(fixture_record *record, int32_t delta) {
	if (record != fixture_original || record->hidden[80] != 173)
		return 1;
	record->number += delta;
	fixture_steps += 1;
	return 0;
}

// Check pointer access qualifications at the actual native call sites.
#define fixture_add(record, delta) _Generic((record), fixture_record *: fixture_add)(record, delta)

// Shared reborrows retain their const pointer and read the complete object.
static inline int32_t fixture_read(const fixture_record *record) {
	return record == fixture_original && record->hidden[80] == 173
		? record->number : -1;
}
#define fixture_read(record) _Generic((record), const fixture_record *: fixture_read)(record)

// Read two simultaneous shared loans without changing their storage.
static inline int32_t fixture_pair(const fixture_record *left, const fixture_record *right) {
	return left == right && left == fixture_original ? 0 : 1;
}

// Retain the raw native alias across a helper field read.
static inline int32_t fixture_count_ok(fixture_count count) {
	return count == UINT64_C(4294967297) ? 0 : 1;
}

// The final byte, hidden bytes, call order and caller-visible value all agree.
static inline int32_t fixture_check(const fixture_record *record) {
	return record == fixture_original && record->number == 42
		&& record->count == UINT64_C(4294967297) && record->bytes[3] == 251
		&& record->hidden[80] == 173 && fixture_steps == 3 ? 42 : 9;
}

#endif
