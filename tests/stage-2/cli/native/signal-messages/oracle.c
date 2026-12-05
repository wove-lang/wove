/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "oracle.h"
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <unistd.h>

#if defined(__APPLE__)
static const unsigned int numbers[5] = {SIGINT, SIGTERM, 0, UINT_MAX, INT_MAX};
#else
static const int numbers[5] = {SIGINT, SIGTERM, 0, -1, INT_MAX};
#endif
static const char *prefixes[4] = {NULL, "", "probe", "\xCE\xBB-prefix"};
static const char *paths[2] = {"message-actual", "message-reference"};
static FILE *captures[2];
static int raw_descriptors[2] = {-1, -1};
static bool owned_files[2];
static int saved_stderr = -1;

/* Restore the original process stderr and release only acquired descriptors, streams and files. */
int fixture_cleanup(void)
{
	int ok = 1;
	/* Restoration precedes closing either capture, including an early active redirection. */
	if (saved_stderr >= 0) {
		if (fflush(stderr) != 0) ok = 0;
		if (dup2(saved_stderr, STDERR_FILENO) != STDERR_FILENO) ok = 0;
		if (close(saved_stderr) != 0) ok = 0;
		saved_stderr = -1;
	}
	/* fdopen transfers each acquired raw descriptor to exactly one owned stream. */
	for (int side = 0; side < 2; ++side) {
		/* Partial setup can stop before or after that ownership transfer. */
		if (captures[side] != NULL) {
			if (fclose(captures[side]) != 0) ok = 0;
			captures[side] = NULL;
		} else if (raw_descriptors[side] >= 0) {
			if (close(raw_descriptors[side]) != 0) ok = 0;
		}
		raw_descriptors[side] = -1;
		/* Exclusive creation is the only path that grants pathname ownership. */
		if (owned_files[side]) {
			if (unlink(paths[side]) != 0) ok = 0;
			owned_files[side] = false;
		}
	}
	return ok;
}

/* Keep captures inside the isolated project and preserve a separate copy of the original stderr. */
int fixture_open(void)
{
	saved_stderr = dup(STDERR_FILENO);
	if (saved_stderr < 0) return 0;
	/* Neither capture may replace a pre-existing directory entry. */
	for (int side = 0; side < 2; ++side) {
		raw_descriptors[side] = open(paths[side], O_CREAT | O_EXCL | O_RDWR, 0600);
		/* Release every earlier acquisition when setup cannot continue. */
		if (raw_descriptors[side] < 0) {
			fixture_cleanup();
			return 0;
		}
		owned_files[side] = true;
		captures[side] = fdopen(raw_descriptors[side], "w+");
		/* A failed stream conversion leaves the raw descriptor owned by cleanup. */
		if (captures[side] == NULL) {
			fixture_cleanup();
			return 0;
		}
		raw_descriptors[side] = -1;
	}
	return 1;
}

/* Expose the selected native signed/unsigned domain through a lossless wider test value. */
int64_t fixture_number(int slot)
{
	return numbers[slot];
}

/* Observe the complete native number, since unknown-signal output need not print that number. */
bool fixture_value(int slot, FixtureSignalNumber observed)
{
	return observed == numbers[slot];
}

/* Reset a reused capture without depending on its previous length or buffered read position. */
static int reset_capture(FILE *capture)
{
	/* Synchronize stdio and the shared native file offset before truncating prior output. */
	if (fflush(capture) != 0 || ftruncate(fileno(capture), 0) != 0
		|| fseek(capture, 0, SEEK_SET) != 0) return 0;
	clearerr(capture);
	return 1;
}

/* Redirect only the actual call's stderr, then seed its native errno immediately before entry. */
int fixture_begin(void)
{
	if (fflush(stderr) != 0 || !reset_capture(captures[0])) return 0;
	if (dup2(fileno(captures[0]), STDERR_FILENO) != STDERR_FILENO) return 0;
	errno = EDOM;
	return 1;
}

/* Compare the complete byte streams without a guessed message capacity or locale-specific text. */
static int same_output(void)
{
	if (fseek(captures[0], 0, SEEK_SET) != 0 || fseek(captures[1], 0, SEEK_SET) != 0) return 0;
	int actual, reference;
	/* The first differing byte or a read error identifies a native-output mismatch. */
	do {
		actual = fgetc(captures[0]);
		reference = fgetc(captures[1]);
		if (actual != reference) return 0;
	} while (actual != EOF);
	return !ferror(captures[0]) && !ferror(captures[1]);
}

/* Capture native errno before flushing, execute the independent C call and always restore stderr. */
int fixture_compare(int slot, int prefix)
{
	const int actual_errno = errno;
	if (fflush(stderr) != 0) return 0;
	if (dup2(saved_stderr, STDERR_FILENO) != STDERR_FILENO) return 0;
	if (!reset_capture(captures[1])) return 0;
	if (dup2(fileno(captures[1]), STDERR_FILENO) != STDERR_FILENO) return 0;
	errno = EDOM;
	psignal(numbers[slot], prefixes[prefix]);
	const int reference_errno = errno;
	const int flushed = fflush(stderr);
	if (dup2(saved_stderr, STDERR_FILENO) != STDERR_FILENO) return 0;
	return flushed == 0 && actual_errno == reference_errno && same_output();
}
