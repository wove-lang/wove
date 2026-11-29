/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */

#include <errno.h>
#include <stdlib.h>
#include "failure.h"

static int active;
static void *descriptor;
static int acquired;
static int released;

static void verify_cleanup(void) {
	if (acquired != released) { _Exit(99); }
}

char *fixture_snapshot_failure(int32_t mode) {
	static char bytes[] = {3, 0};
	if (atexit(verify_cleanup) != 0) { _Exit(98); }
	active = mode;
	errno = 19;
	return bytes;
}

int32_t fixture_snapshot_errno(void) { return errno; }

void *fixture_snapshot_malloc(size_t size) {
	if (active == 1) { return NULL; }
	void *value = malloc(size);
	if (active && value != NULL) { descriptor = value; ++acquired; errno = 86; }
	return value;
}

void *fixture_snapshot_calloc(size_t count, size_t size) {
	if (active == 2) { return NULL; }
	void *value = calloc(count, size);
	if (active) { errno = 87; }
	return value;
}

void fixture_snapshot_free(void *value) {
	if (descriptor != NULL && value == descriptor) { descriptor = NULL; ++released; }
	free(value);
}
