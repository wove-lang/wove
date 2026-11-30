/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <stdint.h>
#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <unistd.h>
#ifdef FIXTURE_BAD_RESULT
typedef int *fixture_result;
#else
typedef char *fixture_result;
#endif
static int32_t fixture_calls;
static int32_t fixture_dimensions;
static int32_t fixture_expected_calls;
static char *fixture_mapping;
static size_t fixture_page;
static char fixture_rows[] = {'a', 0, 0, (char)0xff, 'b', 0};
/* The caller declares the exact count and readable extent of the selected backing. */
static inline fixture_result fixture_packed(int32_t kind, int32_t count, int32_t bound) {
	(void)count; (void)bound;
	++fixture_calls;
	errno = 19;
	return kind == 0 ? (fixture_result)0 : (fixture_result)(void *)fixture_rows;
}
/* Later native mutation must not change an already copied row. */
static inline void fixture_mutate(void) { fixture_rows[0] = 'z'; }
/* Observe errno before a later call can replace it. */
static inline int32_t fixture_errno(void) { return errno; }

/* Reuse one producer for a literal count/bound contract. */
static inline fixture_result fixture_literal(int32_t kind) { return fixture_packed(kind, 0, 0); }
/* Native alias dimensions retain their unsigned size_t range. */
static inline fixture_result fixture_native(int32_t kind, size_t count, size_t bound) {
	(void)count; (void)bound;
	return fixture_packed(kind, 0, 0);
}
__extension__ typedef unsigned __int128 fixture_u128;
/* Wide dimensions must be checked before any conversion to the runtime descriptor type. */
static inline fixture_result fixture_wide(int32_t kind, fixture_u128 count, fixture_u128 bound) {
	(void)count; (void)bound;
	return fixture_packed(kind, 0, 0);
}
/* Capture each dimension's side effect exactly once. */
static inline int32_t fixture_dimension(int32_t value) { ++fixture_dimensions; return value; }
/* Observe both operand and producer evaluation counts. */
static inline int32_t fixture_evaluations(void) { return fixture_dimensions == 2 && fixture_calls == 1 ? 42 : 1; }
/* Fail a runtime trap if it entered the producer with an invalid dimension. */
static void fixture_check_calls(void) { if (fixture_calls != fixture_expected_calls) { _Exit(91); } }
/* Arm the fatal-path check after any setup calls have completed. */
static inline void fixture_expect_no_call(void) { fixture_expected_calls = fixture_calls; atexit(fixture_check_calls); }
/* Return the full unsigned native range without narrowing in Wove. */
static inline size_t fixture_maximum(void) { return (size_t)-1; }
/* Put the last promised NUL immediately before an unreadable page. */
static inline char *fixture_guarded(int32_t kind) {
	long page = sysconf(_SC_PAGESIZE);
	if (page <= 0) { return NULL; }
	fixture_page = (size_t)page;
	void *mapping = mmap(NULL, fixture_page * 2, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON, -1, 0);
	if (mapping == MAP_FAILED) { return NULL; }
	fixture_mapping = mapping;
	if (mprotect(fixture_mapping + fixture_page, fixture_page, PROT_NONE) != 0) { return NULL; }
	char *end = fixture_mapping + fixture_page;
	if (kind == 0) { return end; }
	end[-2] = 'a'; end[-1] = 0;
	return end - 2;
}
/* Release guarded backing only after the owned snapshot is complete. */
static inline void fixture_release_guard(void) { munmap(fixture_mapping, fixture_page * 2); }
#define fixture_macro(kind, count, bound) fixture_packed((kind), (count), (bound))

/* A genuine native owner supplies stable packed storage for the complete call loan. */
typedef struct fixture_owner { char bytes[6]; } *fixture_owner;
/* Populate a native owner before beginning a borrowed snapshot. */
static inline fixture_owner fixture_owner_new(void) {
	fixture_owner value = malloc(sizeof *value);
	if (value != NULL) { const char bytes[] = {'a',0,0,(char)0xff,'b',0}; for (size_t i=0;i<6;++i) { value->bytes[i]=bytes[i]; } }
	return value;
}
/* Retire source backing only after the copied result has become independent. */
static inline int32_t fixture_owner_drop(fixture_owner value) {
	if (value != NULL) { for (size_t i=0;i<6;++i) { value->bytes[i]=0; } free(value); }
	return 0;
}
/* Lend the native owner's byte backing without transferring it. */
static inline const char *fixture_owner_read(fixture_owner value) { return value->bytes; }
/* The second operand exercises a later attempt to consume a still-borrowed owner. */
static inline const char *fixture_owner_effect(fixture_owner value, int32_t status) { (void)status; return value->bytes; }
/* Preserve adjacent empty entries and a trailing empty row. */
static inline char *fixture_empties(void) { static char rows[] = {0,0,'x',0,0}; return rows; }

#define fixture_literal_macro(kind) fixture_literal(kind)

#define fixture_packed_choice(value) __builtin_choose_expr((value) == 1, fixture_literal(1), (int *)0)
