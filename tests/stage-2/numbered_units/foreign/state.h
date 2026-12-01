// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_FOREIGN_STATE_H
#define WOVE_FOREIGN_STATE_H

#if __INCLUDE_LEVEL__ != 1
#error foreign context lost translation-unit include depth
#endif

static int counter;

static inline void fixture_reset(void) {
	counter = 0;
}

static inline int fixture_step(int value) {
	counter += value;
	return counter;
}

#if defined(__APPLE__)
#define FIXTURE_LINK_NAME "_fixture_linked_alias"
#else
#define FIXTURE_LINK_NAME "fixture_linked_alias"
#endif

#if defined(WOVE_ARITY_FOREIGN)
int fixture_alias(int first) __asm__(FIXTURE_LINK_NAME);
#elif defined(WOVE_BAD_FOREIGN)
int fixture_alias(long first, int second) __asm__(FIXTURE_LINK_NAME);
#elif defined(WOVE_KNR_FOREIGN)
int fixture_alias() __asm__(FIXTURE_LINK_NAME);
#else
int fixture_alias(int first, int second) __asm__(FIXTURE_LINK_NAME);
#endif

#if defined(WOVE_MACRO_FOREIGN)
#define fixture_alias(first, second) ((second) - (first))
#endif

#endif
