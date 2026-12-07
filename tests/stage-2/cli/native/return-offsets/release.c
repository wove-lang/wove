// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#undef free
#include "native.h"
#include <errno.h>
#include <stdlib.h>
#include <stdio.h>
static const void *watched[2];
static unsigned released;
static unsigned expected;
static bool armed;

// Check only the two exact scratch bases received by this call, never global allocation counts.
static void verify_release(void) {
	// Both successful cleanup and failure-before-first-release have explicit expectations.
	if (watched[0] == NULL || watched[1] == NULL || released != expected) { _Exit(96); }
	fputs(expected == 3u ? "scratch released\n" : "scratch live\n", stdout);
}

// Register the failure observer before the compiler prepares either input.
void fixture_arm(bool success) {
	expected = success ? 3u : 0u;
	armed = true;
	// The production runtime trap exits normally and therefore runs this observer.
	if (atexit(verify_release) != 0) { _Exit(97); }
}

// Receive both actual allocation bases, perturb errno, and expose a selected valid or malformed result.
const void *fixture_mixed(const char *text, const uint16_t *units, int32_t mode, uint16_t **end) {
	watched[0] = text;
	watched[1] = units;
	// Input bytes and typed elements must both be intact when native code receives them.
	if (text[0] != 'a' || text[1] != '\0' || units[0] != 257 || units[1] != 1025 || units[2] != 0) { _Exit(98); }
	*end = (uint16_t *)units + 2 + (mode == 3);
	errno = EDOM;
	// One-past the appended byte terminator is legal to form and must be rejected before either free.
	return mode == 2 ? text + 2 : mode == 3 ? NULL : text;
}

// Intercept only free; the real allocator and its address identities remain unchanged.
void fixture_return_free(void *value) {
	// Record exact input identities without dereferencing any released storage.
	if (armed && value != NULL) {
		// The selected string occupies the base of its sole string slab.
		if (value == watched[0]) { released |= 1u; }
		// The typed input is a distinct live allocation with independent cleanup.
		if (value == watched[1]) { released |= 2u; }
	}
	free(value);
	errno = ERANGE;
}
