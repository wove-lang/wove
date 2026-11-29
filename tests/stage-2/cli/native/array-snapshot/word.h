// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_TEST_ARRAY_SNAPSHOT_H
#define WOVE_TEST_ARRAY_SNAPSHOT_H

#include <stddef.h>

typedef unsigned long fixture_word;
typedef unsigned long long fixture_empty_word;

#if defined(WOVE_TEST_BAD_INPUT)
typedef unsigned int fixture_input;
#else
typedef fixture_word fixture_input;
#endif

#if defined(WOVE_TEST_BAD_RESULT)
typedef unsigned int fixture_result;
#else
typedef fixture_word fixture_result;
#endif

static int fixture_calls;

// Overwrite the same native storage on every invocation.
static inline fixture_result *fixture_snapshot(fixture_input *input) {
	static fixture_result words[3];
	++fixture_calls;
	words[0] = input[2];
	words[1] = input[1];
	words[2] = input[0];
	return words;
}

// An empty result still evaluates its native call, even when it returns null.
static inline fixture_empty_word *fixture_empty(void) {
	++fixture_calls;
	return NULL;
}

// A positive snapshot rejects null before the copy.
static inline fixture_word *fixture_null(void) {
	return NULL;
}

// Report native evaluation count independently of the snapshot contents.
static inline int fixture_count(void) {
	return fixture_calls;
}

#endif
