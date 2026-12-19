// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_RECORD_INIT_FIXTURE_H
#define WOVE_RECORD_INIT_FIXTURE_H

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

typedef int32_t wove_word;
typedef int32_t wove_other_word;

struct wove_child {
	int32_t marker;
};

struct wove_words {
	wove_word first;
	int32_t second;
	int32_t visible_zero;
	struct wove_child nested;
	void *hidden;
};

static int32_t calls;
static int32_t word_calls;
static int32_t number_calls;

// Return the next observable value through the declared native alias.
static inline wove_word next_word(void) { ++word_calls; return ++calls * 11; }

// Return the next value through the built-in Wove integer type.
static inline int32_t next_number(void) { ++number_calls; return ++calls * 11; }

// Check the initialized fields and the native members outside the initializer list.
static inline int32_t verify_words(const struct wove_words *words) {
	return calls == 2 && word_calls == 1 && number_calls == 1 &&
		words->first == 22 && words->second == 11 &&
		words->visible_zero == 0 && words->nested.marker == 0 && words->hidden == NULL ? 42 : 1;
}

union wove_choice {
	int32_t small;
	int64_t large;
	void *hidden;
};

// Read only the active member of each by-value operand.
static inline int32_t check_choices(union wove_choice left, union wove_choice right) {
	return left.small == -7 && right.large == INT64_C(4294967297) ? 42 : 1;
}

#define READ_CHOICE 7

// Recover the actual by-value union from the selected variadic slot.
static inline int32_t read_choice(int command, ...) {
	va_list args;
	va_start(args, command);
	union wove_choice choice = va_arg(args, union wove_choice);
	va_end(args);
	return command == READ_CHOICE && number_calls == 1 ? choice.small : -1;
}

#endif
