/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "exclusive-epoch.h"
#include <stddef.h>
#include <stdlib.h>

int wove_test_main(int argc, char **argv);
static unsigned active;
static unsigned requests;
static unsigned finished;
static unsigned control_requests;

/* The epoch begins after host argv transport and before any None constructor. */
void fixture_epoch_arm(void) {
	if (active || finished) { _Exit(91); }
	active = 1;
	requests = 0;
}

/* None construction, forwarding and retirement must make no allocation request. */
uint32_t fixture_epoch_disarm(void) {
	if (!active || finished) { _Exit(92); }
	active = 0;
	finished = 1;
	return requests;
}

/* Observe the unchanged runtime allocation boundary, not generated-source text. */
void *tracked_malloc(size_t size) {
	if (active) { ++requests; }
	if (finished) { ++control_requests; }
	return malloc(size);
}

/* Backing allocations count independently of descriptors in the same epoch. */
void *tracked_calloc(size_t count, size_t size) {
	if (active) { ++requests; }
	if (finished) { ++control_requests; }
	return calloc(count, size);
}

/* Keep real runtime cleanup intact before, during and after the tracked epoch. */
void tracked_free(void *pointer) { free(pointer); }

/* A real fixture-owned allocation after the epoch proves interception is active. */
int main(void) {
	char name[] = "optional-exclusive-none";
	char *argv[] = {name, NULL};
	int result = wove_test_main(1, argv);
	/* The exercised post-epoch owner proves runtime interception while None itself stayed allocation-free. */
	if (result != 42 || active || !finished || requests != 0 || control_requests == 0) {
		return 93;
	}
	return result;
}
