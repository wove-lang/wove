/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#ifndef WOVE_SEED_ORIGINAL_CSTR_H
#define WOVE_SEED_ORIGINAL_CSTR_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

static uintptr_t fixture_address;

/* Retain only the numeric identity for subsequent original-backing observations. */
static inline void fixture_remember(const unsigned char *bytes, uint32_t length)
{
	fixture_address = length == 4 ? (uintptr_t)bytes : 0;
}

/* A copied template has a different address and cannot satisfy this operation. */
static inline char *fixture_write(char *text)
{
	if ((uintptr_t)text != fixture_address) return NULL;
	text[0] = 'Z';
	return text;
}

/* The borrowed result must carry the exact native pointer, without a snapshot. */
static inline bool fixture_matches(char *value)
{
	return (uintptr_t)value == fixture_address;
}

/* Return genuine null while leaving the caller's backing untouched. */
static inline char *fixture_absent(char *text)
{
	(void)text;
	return NULL;
}

/* Read the same terminated view and leave bytes beyond its terminator intact. */
static inline bool fixture_read(const char *text)
{
	return (uintptr_t)text == fixture_address && text[0] == 'Z' && text[1] == 0;
}
#endif
