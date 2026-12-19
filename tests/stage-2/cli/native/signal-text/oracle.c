/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "oracle.h"
#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>

enum { SAMPLE_COUNT = 5 };
static const int numbers[SAMPLE_COUNT] = {SIGINT, SIGTERM, 0, -1, INT_MAX};
static unsigned char *copies[SAMPLE_COUNT];
static size_t lengths[SAMPLE_COUNT];
static bool present[SAMPLE_COUNT];
static int native_errno[SAMPLE_COUNT];

/* Release every independently copied native reference on normal, early and partial paths. */
int fixture_cleanup(void)
{
	/* A missing or empty native description does not acquire an allocation. */
	for (int slot = 0; slot < SAMPLE_COUNT; ++slot) {
		free(copies[slot]);
		copies[slot] = NULL;
		lengths[slot] = 0;
		present[slot] = false;
	}
	return 1;
}

/* Copy each native description immediately, preserving its original presence and errno. */
int fixture_open(void)
{
	/* Each later native call may invalidate the previous library-owned pointer. */
	for (int slot = 0; slot < SAMPLE_COUNT; ++slot) {
		errno = EDOM;
		const char *text = strsignal(numbers[slot]);
		native_errno[slot] = errno;
		present[slot] = text != NULL;
		/* Native absence is a result, not a fabricated empty string. */
		if (text == NULL) continue;
		lengths[slot] = strlen(text);
		/* Empty present text needs no allocation but keeps its distinct presence bit. */
		if (lengths[slot] == 0) continue;
		copies[slot] = malloc(lengths[slot]);
		/* Partial allocation failure releases only the already acquired reference copies. */
		if (copies[slot] == NULL) {
			fixture_cleanup();
			return 0;
		}
		memcpy(copies[slot], text, lengths[slot]);
	}
	return 1;
}

/* Supply native signal integers without assuming a cross-platform numeric encoding. */
int fixture_number(int slot)
{
	return numbers[slot];
}

/* Compare the immediate Wove call's observed errno with its independently seeded native call. */
bool fixture_errno(int slot, int observed)
{
	return observed == native_errno[slot];
}

/* Exercise later native scratch reuse without re-reading a reference through that scratch. */
void fixture_invalidate(int slot)
{
	(void)strsignal(numbers[(slot + 1) % SAMPLE_COUNT]);
	(void)strsignal(INT_MAX - 1);
	(void)strerror(EINVAL);
}

/* Compare presence and complete bytes against the fixture-owned pre-call reference copy. */
bool fixture_match(int slot, const unsigned char *text, uint32_t length, bool actual_present)
{
	return actual_present == present[slot] && length == lengths[slot]
		&& (length == 0 || memcmp(text, copies[slot], length) == 0);
}

#if defined(__linux__) && defined(_GNU_SOURCE)
/* The error-only consumer uses the first oracle slot and the usual comparison and cleanup. */
bool fixture_capture_error(int number, locale_t locale)
{
	const char *message = strerror_l(number, locale);
	if (message == NULL) return false;
	copies[0] = (unsigned char *)strdup(message);
	if (copies[0] == NULL) return false;
	lengths[0] = strlen(message);
	present[0] = true;
	return true;
}
#endif
