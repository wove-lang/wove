// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_CHAR_QUERIES_ORACLE_H
#define WOVE_CHAR_QUERIES_ORACLE_H
#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <unistd.h>

_Static_assert(_Generic(&confstr, size_t (*)(int, char *, size_t): 1, default: 0), "confstr prototype");
_Static_assert(_Generic(&gethostname, int (*)(char *, size_t): 1, default: 0), "gethostname prototype");
_Static_assert(_Generic(&getlogin_r, int (*)(char *, size_t): 1, default: 0), "getlogin_r prototype");
_Static_assert(_Generic(_CS_PATH, int: 1, default: 0), "_CS_PATH native int");
static size_t (* volatile oracle_confstr)(int, char *, size_t) = confstr;
static int (* volatile oracle_hostname)(char *, size_t) = gethostname;
static int (* volatile oracle_login)(char *, size_t) = getlogin_r;

// Initialize every byte so unused and partially written storage remains defined.
static inline void fixture_fill(char *buffer, size_t count) {
	memset(buffer, 0x5a, count);
}

// Check the selected native selector without fixing its implementation-defined integer value.
static inline bool fixture_selector(int actual) {
	return actual == _CS_PATH;
}

// Verify the entire suffix outside the explicitly supplied native capacity.
static inline bool fixture_guard(const char *buffer, size_t count, size_t capacity) {
	// Never inspect a suffix outside the live backing supplied by Wove.
	if (capacity >= count) {
		return false;
	}
	// All trailing sentinels must survive short and full-capacity native calls.
	for (size_t i = capacity; i < count; ++i) {
		if ((unsigned char)buffer[i] != 0x5a) {
			return false;
		}
	}
	return true;
}

// Compare required length, errno and defined terminated/truncated text with an independent C call.
static inline bool fixture_confstr(const char *buffer, size_t count, size_t capacity,
		int selector, size_t actual, int actual_errno) {
	char expected[1025];
	// The fixture only exercises positive capacities that fit the independent oracle backing.
	if (!capacity || capacity > 1024 || !fixture_guard(buffer, count, capacity)) {
		return false;
	}
	fixture_fill(expected, sizeof(expected));
	errno = EDOM;
	size_t result = oracle_confstr(selector, expected, capacity);
	int result_errno = errno;
	// A failed or undefined variable does not grant any output-text promise.
	if (result != actual || result_errno != actual_errno) {
		return false;
	}
	// Successful confstr always terminates within the positive capacity, even on truncation.
	if (result) {
		size_t copied = result < capacity ? result : capacity;
		return expected[copied - 1] == '\0' && buffer[copied - 1] == '\0'
			&& memcmp(buffer, expected, copied) == 0;
	}
	return true;
}

// Compare native status/errno and only inspect successful output, retaining platform truncation rules.
static inline bool fixture_identity(const char *buffer, size_t count, size_t capacity,
		int login, int actual, int actual_errno) {
	char expected[1025];
	// Login state may be unavailable; that legitimate native error is compared without reading text.
	if (!capacity || capacity > 1024 || !fixture_guard(buffer, count, capacity)) {
		return false;
	}
	fixture_fill(expected, sizeof(expected));
	errno = EDOM;
	int result = login ? oracle_login(expected, capacity) : oracle_hostname(expected, capacity);
	int result_errno = errno;
	// Preserve the distinction between getlogin_r error numbers and gethostname's -1 result.
	if (result != actual || result_errno != actual_errno) {
		return false;
	}
	// Only success permits comparing text; an unterminated truncated hostname stays bounded.
	if (result == 0) {
		const char *end = memchr(expected, '\0', capacity);
		// Successful login names must terminate, unlike a truncated hostname.
		if (login && !end) {
			return false;
		}
		size_t copied = end ? (size_t)(end - expected) + 1 : capacity;
		return memcmp(buffer, expected, copied) == 0;
	}
	return true;
}
#endif
