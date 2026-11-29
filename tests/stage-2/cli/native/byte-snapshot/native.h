/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */

#include <limits.h>
#include <stdint.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

static char fixture_backing[] = {3, 2, 0};
static char fixture_stop[] = {3, CHAR_MAX};
static char fixture_zero[] = {0};
static char fixture_first_stop[] = {CHAR_MAX};
static char fixture_high[] = {(char)0x80, (char)0xfe, 0};
static char fixture_literal[] = {8};
static char fixture_ff[] = {(char)0x80, (char)0xfe, (char)0xff};
static char fixture_binary[] = {3, 0, 4, (char)0xff};
static char *fixture_mapping;
static size_t fixture_page_size;

#ifdef FIXTURE_BAD_RESULT
typedef int *fixture_result;
#else
typedef char *fixture_result;
#endif

static inline fixture_result fixture_sequence(int32_t kind) {
	char *result;
	switch (kind) {
	case 0: return 0;
	case 1: result = fixture_backing; break;
	case 2: result = fixture_stop; break;
	case 3: result = fixture_zero; break;
	case 4: result = fixture_first_stop; break;
	case 6: result = fixture_literal; break;
	case 7: result = fixture_ff; break;
	case 8: result = fixture_binary; break;
	default: result = fixture_high; break;
	}
	return (fixture_result)(void *)result;
}
static inline int32_t fixture_charmax(void) { return CHAR_MAX; }
static inline int *fixture_wrong(void) { static int value; return &value; }
static inline void fixture_mutate(void) { fixture_backing[0] = 99; }

static inline char *fixture_guarded(int32_t kind) {
	if (fixture_mapping == NULL) {
		long page = sysconf(_SC_PAGESIZE);
		if (page <= 0) { return NULL; }
		fixture_page_size = (size_t)page;
		void *mapping = mmap(NULL, fixture_page_size * 2, PROT_READ | PROT_WRITE,
			MAP_PRIVATE | MAP_ANON, -1, 0);
		if (mapping == MAP_FAILED) { return NULL; }
		fixture_mapping = mapping;
		if (mprotect(fixture_mapping + fixture_page_size, fixture_page_size, PROT_NONE) != 0) { return NULL; }
	}
	if (kind == 2) { return fixture_mapping + fixture_page_size; }
	char *last = fixture_mapping + fixture_page_size - 1;
	*last = kind == 0 ? 0 : CHAR_MAX;
	return last;
}

static inline void fixture_guard_release(void) {
	if (fixture_mapping != NULL) { munmap(fixture_mapping, fixture_page_size * 2); fixture_mapping = NULL; }
}
