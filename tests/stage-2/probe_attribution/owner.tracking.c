// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stdio.h>
#include <stdlib.h>
#include <sys/resource.h>
#include <time.h>
#include "../../../runtime/wove_runtime.h"

int wove_test_main(int argc, char **argv);
static void *descriptor;
static void *backing;
static unsigned allocated;
static unsigned released;
static size_t expected_elements;
static void *argument_rows;
static size_t expected_argument_bytes;
static unsigned argument_allocations;

// Every injected owner exercise must avoid native clocks and unexpected heap work.
static _Noreturn void fail(const char *message) {
	fputs(message, stderr);
	fputc('\n', stderr);
	exit(EXIT_FAILURE);
}

// One phase-array descriptor is the invocation's only heap owner.
void *tracked_malloc(size_t size) {
	// The unchanged host-entry ABI captures multiple argv rows before entering Wove.
	if (expected_argument_bytes != 0 && argument_allocations == 0) {
		if (size != expected_argument_bytes) { fail("unexpected host argument allocation"); }
		argument_allocations = 1;
		argument_rows = malloc(size);
		return argument_rows;
	}
	// The prior exercise has completed cleanup before another root is formed.
	if (descriptor != NULL || backing != NULL || allocated != 0) {
		fail("unexpected telemetry descriptor allocation");
	}
	allocated = 1;
	descriptor = malloc(size);
	return descriptor;
}

// The collector stays inline; only the original small phase rows need backing storage.
void *tracked_calloc(size_t count, size_t size) {
	// A zero-length phase array retains the runtime's one-element empty backing.
	if (descriptor == NULL || backing != NULL || count != expected_elements || size != 32) {
		fail("unexpected telemetry backing allocation");
	}
	backing = calloc(count, size);
	return backing;
}

// Require the original backing and descriptor to be released in that order exactly once.
void tracked_free(void *pointer) {
	if (pointer == NULL) { return; }
	// The host argument loan outlives the lexical owner and is released after Wove returns.
	if (pointer == argument_rows) {
		if (released != 1 || descriptor != NULL || backing != NULL) { fail("early host argument release"); }
		argument_rows = NULL;
		free(pointer);
		return;
	}
	// No owner temporary may release the live phase storage early or twice.
	if (pointer == backing) {
		backing = NULL;
	} else if (pointer == descriptor && backing == NULL && released == 0) {
		descriptor = NULL;
		released = 1;
	} else {
		fail("unexpected telemetry cleanup");
	}
	free(pointer);
}

// Disabled and finalized measurement helpers must return before either clock.
int fixture_clock_gettime(clockid_t clock, struct timespec *stamp) {
	(void)clock;
	(void)stamp;
	fail("unexpected telemetry wall clock");
}

// RUSAGE_SELF is also forbidden on these entirely injected measurement paths.
#ifdef __linux__
int fixture_getrusage(__rusage_who_t who, struct rusage *usage) {
#else
int fixture_getrusage(int who, struct rusage *usage) {
#endif
	(void)who;
	(void)usage;
	fail("unexpected telemetry CPU clock");
}

// Exercise normal, early, opt-out and unavailable-start cleanup independently.
int main(void) {
	char *arguments[] = {"owner", "first", "second", "third", NULL};
	// Each lexical root must finish before the next test can allocate its phase owner.
	for (int count = 1; count <= 4; ++count) {
		// Ten current phases plus the root row; the removed symbol-tool phase owns no row.
		expected_elements = count == 4 ? 1 : 11;
		expected_argument_bytes = count == 1 ? 0 : (size_t)count * sizeof(wvrt_slice);
		argument_allocations = 0;
		allocated = 0;
		released = 0;
		int result = wove_test_main(count, arguments);
		// A successful Wove result alone does not establish exact cleanup or absence of table allocations.
		if (result != 42 || allocated != 1 || released != 1 || descriptor != NULL || backing != NULL ||
				argument_rows != NULL || argument_allocations != (unsigned)(count > 1)) {
			fail("missing telemetry owner cleanup");
		}
	}
	return 0;
}
