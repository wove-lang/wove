// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_FIXTURE_WORDEXP_ORACLE_H
#define WOVE_FIXTURE_WORDEXP_ORACLE_H
#include <wordexp.h>
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

_Static_assert(__builtin_types_compatible_p(__typeof__(&wordexp),
	int (*)(const char *, wordexp_t *, int)), "wordexp prototype");
_Static_assert(__builtin_types_compatible_p(__typeof__(&wordfree),
	void (*)(wordexp_t *)), "wordfree prototype");
_Static_assert(__builtin_types_compatible_p(__typeof__(((wordexp_t *)0)->we_wordc), size_t), "word count type");
_Static_assert(__builtin_types_compatible_p(__typeof__(((wordexp_t *)0)->we_wordv), char **), "word table type");
_Static_assert(__builtin_types_compatible_p(__typeof__(((wordexp_t *)0)->we_offs), size_t), "word offset type");

// Compare every always-visible flag and status against the actual included header.
static inline bool fixture_constants(int append, int dooffs, int nocmd, int reuse,
	int showerr, int undef, int badchar, int badval, int cmdsub, int nospace, int syntax) {
	return append == WRDE_APPEND && dooffs == WRDE_DOOFFS && nocmd == WRDE_NOCMD &&
		reuse == WRDE_REUSE && showerr == WRDE_SHOWERR && undef == WRDE_UNDEF &&
		badchar == WRDE_BADCHAR && badval == WRDE_BADVAL && cmdsub == WRDE_CMDSUB &&
		nospace == WRDE_NOSPACE && syntax == WRDE_SYNTAX;
}

// Independently invoke libc and compare the result's offset, count and exact word bytes.
static inline bool fixture_compare(const wordexp_t *actual, const char *input) {
	wordexp_t reference = {0};
	reference.we_offs = actual->we_offs;
	const int status = wordexp(input, &reference, WRDE_DOOFFS);
	bool same = status == 0 && actual->we_wordc == reference.we_wordc;
	// Reserved slots belong to the native table, not to the returned word view.
	if (same && actual->we_wordv != NULL) {
		for (size_t index = 0; index < actual->we_offs; ++index) {
			if (actual->we_wordv[index] != NULL) { same = false; }
		}
	}
	// Successful expansion preserves order and each word's exact bytes.
	if (same) {
		for (size_t index = 0; index < actual->we_wordc; ++index) {
			if (strcmp(actual->we_wordv[actual->we_offs + index],
				reference.we_wordv[reference.we_offs + index]) != 0) { same = false; }
		}
	}
	// Only successful or partial native results establish a cleanup obligation.
	if (status == 0 || status == WRDE_NOSPACE) { wordfree(&reference); }
	return same;
}

#if defined(__APPLE__) || defined(__USE_XOPEN)
// The optional value can be an enum rather than a preprocessor macro.
static inline int fixture_nosys(void) { return WRDE_NOSYS; }
#endif

// A loaded Wove row must lend the original string with its exact counted length.
static inline bool fixture_word(const wordexp_t *value, int32_t index,
	const unsigned char *bytes, int32_t length) {
	return index >= 0 && (size_t)index < value->we_wordc && length >= 0 &&
		bytes == (const unsigned char *)value->we_wordv[value->we_offs + (size_t)index] &&
		(size_t)length == strlen(value->we_wordv[value->we_offs + (size_t)index]);
}

#ifdef WOVE_TEST_WORDEXP_MIRROR
#include <stdlib.h>
#include <errno.h>
// One linked fixture owner shares mirror and exit-observer state across native units.
extern int fixture_drop_count;
extern int fixture_live_count;
extern int fixture_call_count;
extern int fixture_attempt_count;
extern int fixture_fail_at;
extern int fixture_exit_calls;
extern int fixture_exit_drops;
extern int fixture_exit_live;

// Fail one allocation of this deterministic mirror, without interposing on libc.
static inline void *fixture_allocate(size_t size, bool clear) {
	++fixture_attempt_count;
	if (fixture_attempt_count == fixture_fail_at) { return NULL; }
	void *result = clear ? calloc(1, size) : malloc(size);
	if (result == NULL) { abort(); }
	++fixture_live_count;
	return result;
}

// Count only native allocations belonging to the deterministic mirror.
static inline void fixture_release(void *value) {
	if (value != NULL) { --fixture_live_count; free(value); }
}

// Implement complete, partial, empty and inactive outcomes with the public native ABI.
static inline int fixture_wordexp(const char *words, wordexp_t *output, int flags) {
	++fixture_call_count;
	if (flags != WRDE_DOOFFS) { abort(); }
	output->we_wordc = 0;
	output->we_wordv = NULL;
	int status = 0;
	if (words[0] == 'n' || words[0] == 's' || words[0] == 'z') {
		status = words[0] == 'n' ? WRDE_BADCHAR : words[0] == 's' ? WRDE_SYNTAX : WRDE_NOSPACE;
		errno = EDOM;
		return status;
	}
	const size_t count = words[0] == 'e' ? 0 : words[0] == 'p' ? 1 : 2;
	output->we_wordv = fixture_allocate((output->we_offs + count + 1) * sizeof(char *), true);
	if (output->we_wordv == NULL) { errno = EDOM; return WRDE_NOSPACE; }
	for (size_t index = 0; index < count; ++index) {
		const char *text = index == 0 ? "alpha" : "beta gamma";
		const size_t size = strlen(text) + 1;
		char *row = fixture_allocate(size, false);
		if (row == NULL) { status = WRDE_NOSPACE; break; }
		memcpy(row, text, size);
		output->we_wordv[output->we_offs + index] = row;
		++output->we_wordc;
	}
	if (words[0] == 'p') { status = WRDE_NOSPACE; }
	errno = EDOM;
	return status;
}

// Observe exactly one destructor for each active complete or partial result.
static inline void fixture_wordfree(wordexp_t *value) {
	++fixture_drop_count;
	for (size_t index = 0; index < value->we_wordc; ++index) {
		fixture_release(value->we_wordv[value->we_offs + index]);
	}
	fixture_release(value->we_wordv);
	value->we_wordv = NULL;
	value->we_wordc = 0;
}

// Start each case only after the preceding mirror allocations have been released.
static inline void fixture_reset(int32_t fail_at) {
	if (fixture_live_count != 0) { abort(); }
	fixture_drop_count = 0;
	fixture_call_count = 0;
	fixture_attempt_count = 0;
	fixture_fail_at = fail_at;
}

// Expose independent observations without changing the mirror's errno.
static inline int fixture_drops(void) { return fixture_drop_count; }
static inline int fixture_live(void) { return fixture_live_count; }
static inline int fixture_calls(void) { return fixture_call_count; }
static inline int fixture_errno(void) { return errno; }
static inline int fixture_expected_errno(void) { return EDOM; }

// A pre-call trap must not enter the producer or destructor a second time.
static inline void fixture_exit_check(void) {
	if (fixture_call_count != fixture_exit_calls || fixture_drop_count != fixture_exit_drops ||
		fixture_live_count != fixture_exit_live) { _Exit(97); }
}

// Register only process-exit observations for the deliberately trapping fixtures.
static inline void fixture_expect(int32_t calls, int32_t drops, int32_t live) {
	fixture_exit_calls = calls;
	fixture_exit_drops = drops;
	fixture_exit_live = live;
	if (atexit(fixture_exit_check) != 0) { abort(); }
}

#define wordexp fixture_wordexp
#define wordfree fixture_wordfree
#endif
#endif
