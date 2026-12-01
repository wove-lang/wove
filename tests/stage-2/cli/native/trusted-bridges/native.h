/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#pragma once

/* Native int parameters/results deliberately differ from the declared Wove widths. */
static inline int native_convert(int value) { return value; }

/* The real declaration requires two operands so Clang diagnoses an actual bad call. */
static inline int native_pair(int left, int right) { return left + right; }

#define NATIVE_VARIADIC(first, ...) ((first) + (__VA_ARGS__))
#define NATIVE_OBJECT 42

#include <stdlib.h>
static int trusted_release_count;

/* Return one allocation whose copy must outlive the authored destructor call. */
static inline char *native_allocate(void) {
	char *text = malloc(3);
	/* Preserve the native allocation-failure convention for the optional snapshot. */
	if (text == NULL) { return NULL; }
	text[0] = '4'; text[1] = '2'; text[2] = '\0';
	return text;
}

/* A destructor's ignored int result must not trigger native signature classification. */
static inline int native_release(char *text) {
	++trusted_release_count;
	free(text);
	return 7;
}

/* Observe exactly one actual release after the native result was copied. */
static inline int native_releases(void) { return trusted_release_count; }
