// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_TEST_DUPLICATION_H
#define WOVE_TEST_DUPLICATION_H
#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// One linked fixture owner shares tracking across the generated native units.
extern uint32_t fixture_dup_calls;
extern uint32_t fixture_dup_releases;
extern uint32_t fixture_dup_failures;
extern int fixture_dup_fail;
extern int fixture_dup_seed;
extern void *fixture_dup_pending;

// Invoke the native allocation independently of the controlled public-call aliases below.
static inline char *fixture_dup_reference(const char *text, size_t maximum, int bounded)
{
	char *(*volatile full)(const char *) = strdup;
	char *(*volatile limited)(const char *, size_t) = strndup;
	return bounded ? limited(text, maximum) : full(text);
}

// Set a reproducible native-call errno and request a synthetic null only in the controlled recipe.
static inline void fixture_dup_prepare(int seed, int fail)
{
	fixture_dup_seed = seed ? ERANGE : EDOM;
	fixture_dup_fail = fail;
	errno = fixture_dup_seed;
}

// Produce one native allocation or an explicit injected native-call failure, without changing input storage.
static inline char *fixture_dup_produce(const char *text, size_t maximum, int bounded)
{
	++fixture_dup_calls;
	// An outstanding native allocation means the previous snapshot omitted its required release.
	if (fixture_dup_pending != NULL) { abort(); }
	errno = fixture_dup_seed;
	// This is an injected native-call result, not a claim that the real allocator failed.
	if (fixture_dup_fail) { ++fixture_dup_failures; errno = ENOMEM; return NULL; }
	fixture_dup_pending = fixture_dup_reference(text, maximum, bounded);
	return fixture_dup_pending;
}

// Preserve the native full-string signature for the controlled public call.
static inline char *fixture_dup_full(const char *text)
{
	return fixture_dup_produce(text, 0, 0);
}

// Preserve the native bounded signature and size_t argument for the controlled public call.
static inline char *fixture_dup_bounded(const char *text, size_t maximum)
{
	return fixture_dup_produce(text, maximum, 1);
}

// Count only the original native allocation; ordinary Wove runtime releases pass through unchanged.
static inline void fixture_dup_free(void *value)
{
	// Clearing before native free also permits the allocator to reuse the same address later.
	if (value != NULL && value == fixture_dup_pending) {
		fixture_dup_pending = NULL;
		++fixture_dup_releases;
		free(value);
		errno = EILSEQ;
		return;
	}
	free(value);
}

// Supply boundary values using the native size_t rather than an assumed pointer width.
static inline size_t fixture_dup_limit(uint32_t which)
{
	const size_t limits[] = {0, 1, 2, 3, 1024, SIZE_MAX};
	return limits[which];
}

// Compare every byte, native nullness and call errno against a separately allocated native reference.
static inline int fixture_dup_match(const unsigned char *output, size_t length,
	const char *text, size_t maximum, int bounded, int actual_errno)
{
	errno = fixture_dup_seed;
	char *expected = fixture_dup_reference(text, maximum, bounded);
	int expected_errno = errno;
	int ok = expected != NULL && actual_errno == expected_errno;
	// The native reference is independent of the public-call wrapper and its release counter.
	if (expected != NULL) {
		size_t expected_length = strlen(expected);
		ok = ok && length == expected_length && memcmp(output, expected, length) == 0;
	}
	free(expected);
	return ok;
}

// Check exact releases only in the injected recipe; the plain recipe exercises the unmodified libc calls.
static inline int fixture_dup_balanced(uint32_t calls, uint32_t failures)
{
#ifdef WOVE_TEST_DUP_TRACK
	return fixture_dup_pending == NULL && fixture_dup_calls == calls &&
		fixture_dup_failures == failures && fixture_dup_releases == calls - failures;
#else
	(void)calls; (void)failures;
	return 1;
#endif
}

// Report whether the current recipe permits deterministic native-call null injection.
static inline int fixture_dup_tracking(void)
{
#ifdef WOVE_TEST_DUP_TRACK
	return 1;
#else
	return 0;
#endif
}

// Object-like aliases preserve the calls and lifecycle names authored by either bridge origin.
#ifdef WOVE_TEST_DUP_TRACK
#define strdup fixture_dup_full
#define strndup fixture_dup_bounded
#define free fixture_dup_free
#endif
#endif
