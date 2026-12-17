/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */

#ifndef WOVE_FIXTURE_INIT_STATUS_H
#define WOVE_FIXTURE_INIT_STATUS_H
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

enum { FIXTURE_PARTIAL = 7, FIXTURE_NEGATIVE = -7, FIXTURE_OTHER = 3 };
#define FIXTURE_UNSIGNED_ZERO 0u
#define FIXTURE_PARTIAL_ALIAS ((unsigned long long)FIXTURE_PARTIAL)
#define FIXTURE_FLOAT_STATUS 7.0
#define FIXTURE_WIDE_STATUS UINT64_MAX
#define FIXTURE_POINTER_STATUS ((void *)0)
#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 202311L
#define FIXTURE_MODE_STATUS FIXTURE_PARTIAL
#else
#define FIXTURE_MODE_STATUS 7.0
#endif
#ifdef FIXTURE_FEATURE_ENABLED
#define FIXTURE_FEATURE_STATUS FIXTURE_PARTIAL
#else
#define FIXTURE_FEATURE_STATUS 7.0
#endif
extern int fixture_dynamic_status;
typedef struct fixture_result {
	size_t count;
	char **words;
	size_t offset;
} fixture_result;
static int fixture_drops;
static int fixture_calls;
static int fixture_live;
static int fixture_fail;
static int fixture_allocations;

/* Supply deterministic allocation failures without depending on a libc implementation. */
static inline void *fixture_allocate(size_t size) {
	++fixture_allocations;
	if (fixture_fail == fixture_allocations) { return NULL; }
	void *value = calloc(1, size);
	if (value != NULL) { ++fixture_live; }
	return value;
}

/* Balance every successful native allocation when its owner is retired. */
static inline void fixture_release(void *value) {
	if (value != NULL) { --fixture_live; free(value); }
}

/* Initialize fresh storage; only zero, PARTIAL, and NEGATIVE guarantee valid ownership and views. */
static inline int fixture_start(fixture_result *output, int32_t mode) {
	++fixture_calls;
	if (mode == 2) { errno = 19; return FIXTURE_OTHER; }
	output->count = 0;
	output->words = NULL;
	if (mode == 3) { errno = 19; return FIXTURE_PARTIAL; }
	output->words = fixture_allocate((output->offset + 3) * sizeof(char *));
	if (output->words == NULL) { errno = 19; return FIXTURE_PARTIAL; }
	for (int index = 0; index < 2; ++index) {
		char *word = fixture_allocate(2);
		if (word == NULL) { errno = 19; return FIXTURE_PARTIAL; }
		word[0] = (char)('a' + index);
		output->words[output->offset + output->count++] = word;
		if (mode == 1 || mode == 4) { errno = 19; return mode == 1 ? FIXTURE_PARTIAL : FIXTURE_NEGATIVE; }
	}
	errno = 19;
	return 0;
}

/* This destructor is valid only for a native result in an explicitly declared initialized state. */
static inline void fixture_drop(fixture_result *output) {
	++fixture_drops;
	for (size_t index = 0; index < output->count; ++index) {
		fixture_release(output->words[output->offset + index]);
	}
	fixture_release(output->words);
}

/* Observe exactly-once destruction after the Wove scope ends. */
static inline int32_t fixture_drop_count(void) { return fixture_drops; }
/* Observe native allocation rollback after any partial result. */
static inline int32_t fixture_live_count(void) { return fixture_live; }
/* Confirm that the adapter does not alter the saved native errno. */
static inline int32_t fixture_errno(void) { return errno; }
/* Arm one of the three native producer allocation boundaries. */
static inline void fixture_fail_allocation(int32_t ordinal) { fixture_fail = ordinal; fixture_allocations = 0; }
/* Return the producer entry count for evaluation and fresh-owner checks. */
static inline int32_t fixture_call_count(void) { return fixture_calls; }

/* A zero return is non-owning here, proving that an explicit status list has no implicit zero member. */
static inline int fixture_zero_inactive(fixture_result *output, int32_t mode) {
	if (mode == 0) { ++fixture_calls; errno = 19; return 0; }
	return fixture_start(output, mode);
}

/* Both output objects are valid partial owners even when any native allocation fails. */
static inline int fixture_pair(fixture_result *left, fixture_result *right) {
	(void)fixture_start(left, 1);
	(void)fixture_start(right, 1);
	return FIXTURE_PARTIAL;
}

/* Combine ordinary C string scratch with a fresh native output and its original errno. */
static inline int fixture_start_text(const char *text, fixture_result *output, int32_t mode) {
	if (text[0] != 'z' || text[1] != 0) { errno = 19; return FIXTURE_OTHER; }
	return fixture_start(output, mode);
}

/* Failed calls may leave the output untouched or write a non-owning address. */
static inline int fixture_handle_init(void **output, int32_t mode) {
	if (*output != NULL) { abort(); }
	if (mode == 0) { return FIXTURE_NEGATIVE; }
	/* Only the selected nonzero status publishes a releasable handle. */
	if (mode == 1) {
		*output = &fixture_calls;
		return 0;
	}
	*output = malloc(1);
	return *output ? FIXTURE_PARTIAL : FIXTURE_NEGATIVE;
}

/* Count the accepted handle once at its scope exit. */
static inline void fixture_handle_drop(void *value) {
	if (value == &fixture_calls) { abort(); }
	++fixture_drops;
	free(value);
}

/* Fail the fixture distinctly if an invalid second initialization reaches the producer. */
static void fixture_verify_one_call(void) { if (fixture_calls != 1) { _Exit(91); } }
/* Register the producer observer before checking the fresh-owner precondition. */
static inline void fixture_expect_one_call(void) { atexit(fixture_verify_one_call); }

/* Expose a deliberately incompatible result type for the native prototype check. */
static inline uint64_t fixture_wide_result(fixture_result *output, int32_t mode) {
	return (uint64_t)fixture_start(output, mode);
}

#define fixture_start_macro(output, mode) fixture_start((output), (mode))
#endif
