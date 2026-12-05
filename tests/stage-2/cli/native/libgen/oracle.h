// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <errno.h>
#include <libgen.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define FIXTURE_PATH_CAPACITY 4096u

struct fixture_outcome {
	unsigned char changed[FIXTURE_PATH_CAPACITY];
	char text[FIXTURE_PATH_CAPACITY + 1u];
	size_t length;
	bool present;
	int error;
};

// Snapshot the native result and all caller bytes before the local path disappears.
static inline bool fixture_reference(int kind, const uint8_t *source, uint32_t length,
		struct fixture_outcome *outcome) {
	// The fixture owns the bound for every generated path and native result.
	if (length > FIXTURE_PATH_CAPACITY) {
		return false;
	}
	char path[FIXTURE_PATH_CAPACITY + 1u];
	// Empty live Wove views need no native pointer access.
	if (length != 0) {
		memcpy(path, source, length);
	}
	path[length] = '\0';
	errno = EDOM;
	char *result = kind == 0 ? basename(path) : dirname(path);
	outcome->error = errno;
	outcome->present = result != NULL;
	// Preserve every caller byte only when the view is nonempty.
	if (length != 0) {
		memcpy(outcome->changed, path, length);
	}
	outcome->length = 0;
	// Absence must not become an empty successful result or a dereference.
	if (result != NULL) {
		outcome->length = strlen(result);
		// The actual result must fit the independently owned reference snapshot.
		if (outcome->length > FIXTURE_PATH_CAPACITY) {
			return false;
		}
		// A zero-length native result does not require either text pointer.
		if (outcome->length != 0) {
			memcpy(outcome->text, result, outcome->length);
		}
	}
	return true;
}

// Compare native presence, exact text, complete input mutation and captured errno.
static inline bool fixture_compare(int kind, const uint8_t *source, uint32_t length,
		const uint8_t *changed, const uint8_t *text, uint32_t text_length,
		bool present, int observed_errno) {
	struct fixture_outcome expected;
	return fixture_reference(kind, source, length, &expected)
		&& expected.present == present && expected.error == observed_errno
		&& (length == 0 || memcmp(expected.changed, changed, length) == 0)
		&& expected.length == text_length
		&& (!present || text_length == 0 || memcmp(expected.text, text, text_length) == 0);
}

// Recheck a retained Wove snapshot after input destruction and further libc calls.
static inline bool fixture_retained(int kind, const uint8_t *source, uint32_t length,
		const uint8_t *text, uint32_t text_length) {
	struct fixture_outcome expected;
	return fixture_reference(kind, source, length, &expected) && expected.present
		&& expected.length == text_length
		&& (text_length == 0 || memcmp(expected.text, text, text_length) == 0);
}
