// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_TEST_MONETARY_ORACLE_H
#define WOVE_TEST_MONETARY_ORACLE_H

#include <monetary.h>
#include <stdbool.h>
#include <string.h>

_Static_assert(_Generic(&strfmon, ssize_t (*)(char *, size_t, const char *, ...): 1, default: 0),
	"strfmon prototype");

static inline bool fixture_monetary_result(const unsigned char *output, size_t capacity,
	const char *format, double first, double second, ssize_t result)
{
	char expected[64];
	ssize_t count = strfmon(expected, sizeof expected, format, first, second);
	return count >= 0 && result == count && (size_t)count < capacity
		&& memcmp(expected, output, (size_t)count + 1) == 0;
}

static inline bool fixture_monetary_error(ssize_t result)
{
	return result == -1;
}

static inline bool fixture_locale_result(const unsigned char *output, size_t capacity, ssize_t result)
{
	const char expected[] = "12.50";
	return capacity >= sizeof expected && result == (ssize_t)sizeof expected - 1
		&& memcmp(expected, output, sizeof expected) == 0;
}

#endif
