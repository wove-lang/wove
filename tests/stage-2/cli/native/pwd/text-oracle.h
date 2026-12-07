// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_PWD_TEXT_ORACLE_H
#define WOVE_PWD_TEXT_ORACLE_H

#include <pwd.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>

// Compare one projected nullable field with a separate reentrant lookup's exact bytes.
static inline _Bool fixture_text(uid_t uid, int32_t field, _Bool present,
	const unsigned char *bytes, size_t length) {
	struct passwd entry = {0};
	struct passwd *result = NULL;
	char scratch[8192];
	// Each independent lookup owns its record and scratch for the complete comparison.
	if (getpwuid_r(uid, &entry, scratch, sizeof scratch, &result) != 0 || result == NULL) {
		return 0;
	}
	const char *expected = NULL;
	// Keep each field's declared native identity visible to the native oracle.
	switch (field) {
	case 0: expected = result->pw_name; break;
	case 1: expected = result->pw_passwd; break;
	case 2: expected = result->pw_gecos; break;
	case 3: expected = result->pw_dir; break;
	case 4: expected = result->pw_shell; break;
	default: return 0;
	}
	// NULL and present-empty have distinct expected presence even at length zero.
	if (expected == NULL) {
		return !present;
	}
	return present && strlen(expected) == length &&
		(length == 0 || memcmp(expected, bytes, length) == 0);
}

#endif
