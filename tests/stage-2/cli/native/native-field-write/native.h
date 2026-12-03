// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_NATIVE_FIELD_WRITE_H
#define WOVE_NATIVE_FIELD_WRITE_H

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef uint64_t native_word;
typedef uint64_t native_other_word;

struct native_child { int32_t marker; native_word word; };
struct native_record {
	native_word word;
	int32_t plain;
	double real;
	bool truth;
	volatile native_word observed;
	struct native_child child;
	unsigned char hidden[8];
};
struct native_readonly { const int32_t locked; int32_t other; };
struct native_bits { unsigned bits : 3; int32_t other; };
struct native_missing { int32_t present; };
struct native_conversion { native_word word; };

static uintptr_t fixture_address;
static struct native_record fixture_expected;
static int32_t fixture_calls;

// Initialize complete native storage, including members outside the Wove view.
static inline void fixture_seed(struct native_record *value) {
	struct native_record initial = {0};
	initial.word = UINT64_C(0x8123456700000000);
	initial.plain = -7;
	initial.real = 1.5;
	initial.child.marker = 17;
	initial.child.word = UINT64_C(0x9234567800000000);
	// Give every hidden byte a distinct value to detect an enclosing-object replacement.
	for (unsigned index = 0; index < sizeof initial.hidden; ++index) initial.hidden[index] = (unsigned char)(0xa0 + index);
	*value = initial;
	fixture_expected = initial;
	fixture_address = (uintptr_t)value;
	fixture_calls = 0;
}

// Return a full-width nominal value and record the precise RHS evaluation count.
static inline native_word fixture_word(void) {
	++fixture_calls;
	native_word value = UINT64_C(0xfedcba9800000000) + (native_word)fixture_calls;
	// The first and third ordered calls supply distinct native members.
	if (fixture_calls == 1) fixture_expected.word = value;
	else fixture_expected.observed = value;
	return value;
}

// Supply the second ordered RHS through a builtin scalar rather than a native alias.
static inline int32_t fixture_plain(void) {
	++fixture_calls;
	fixture_expected.plain = 40 + fixture_calls;
	return fixture_expected.plain;
}

// Update only the independent expected record before Wove performs its own field stores.
static inline void fixture_tail(void) {
	fixture_expected.real = 2.5;
	fixture_expected.truth = true;
	fixture_expected.child.marker = 99;
	fixture_expected.child.word = UINT64_C(4294967307);
}

// Observe the original object, all changed fields, nested storage and hidden canaries.
static inline int32_t fixture_verify(const struct native_record *value, int32_t calls) {
	return fixture_address == (uintptr_t)value && fixture_calls == calls
		&& value->word == fixture_expected.word && value->plain == fixture_expected.plain
		&& value->real == fixture_expected.real && value->truth == fixture_expected.truth
		&& value->observed == fixture_expected.observed
		&& value->child.marker == fixture_expected.child.marker && value->child.word == fixture_expected.child.word
		&& memcmp(value->hidden, fixture_expected.hidden, sizeof value->hidden) == 0 ? 42 : 1;
}

// Mutate the destination during RHS evaluation; the final Wove store must reach that same object afterward.
static inline native_word fixture_touch(struct native_record *value) {
	++fixture_calls;
	value->word = 17;
	value->plain = 42;
	fixture_expected.plain = 42;
	fixture_expected.word = UINT64_C(0xfedcba9800000001);
	return fixture_expected.word;
}

// Let C perform its legal assignment conversion under the authored Wove field type.
static inline int32_t fixture_conversion(const struct native_conversion *value) { return value->word == UINT64_MAX ? 42 : 1; }

// Construct a genuine native owner for the opaque-owner rejection control.
static inline struct native_record *fixture_owner(void) { return calloc(1, sizeof(struct native_record)); }

// Retire only the allocation created by the native owner fixture.
static inline void fixture_drop(struct native_record *value) { free(value); }

#endif
