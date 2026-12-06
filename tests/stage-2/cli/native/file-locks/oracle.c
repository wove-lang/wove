/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "oracle.h"
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <unistd.h>

static const char *files[2] = {"lock-actual", "lock-reference"};
static int descriptors[2][3] = {{-1, -1, -1}, {-1, -1, -1}};
static bool owned_files[2];

/* Compare the four public flags directly with the selected native header. */
int fixture_flags(int shared, int exclusive, int nonblock, int unlock)
{
	return shared == LOCK_SH && exclusive == LOCK_EX
		&& nonblock == LOCK_NB && unlock == LOCK_UN;
}

/* Close all owned descriptions, prove no lock survives, then unlink only created files. */
int fixture_cleanup(void)
{
	int ok = 1;
	/* Actual/reference resources have independent acquisition and cleanup state. */
	for (int side = 0; side < 2; ++side) {
		/* Closing the duplicate as well as the original releases their shared description. */
		for (int slot = 0; slot < 3; ++slot) {
			/* Partial setup leaves unacquired slots at the invalid sentinel. */
			if (descriptors[side][slot] >= 0) {
				if (close(descriptors[side][slot]) != 0) ok = 0;
				descriptors[side][slot] = -1;
			}
		}
		/* A fresh nonblocking lock must succeed after every owned description closes. */
		if (owned_files[side]) {
			int probe = open(files[side], O_RDWR);
			/* Never turn a failed reopen into a claim that the earlier locks were released. */
			if (probe < 0) {
				ok = 0;
			} else {
				if (flock(probe, LOCK_EX | LOCK_NB) != 0) ok = 0;
				if (close(probe) != 0) ok = 0;
			}
			if (unlink(files[side]) != 0) ok = 0;
			owned_files[side] = false;
		}
	}
	return ok;
}

/* Create two independent files, with an original, a duplicate and a separate open for each. */
int fixture_open(void)
{
	/* Exclusive creation prevents cleanup from acquiring an existing pathname. */
	for (int side = 0; side < 2; ++side) {
		descriptors[side][0] = open(files[side], O_CREAT | O_EXCL | O_RDWR, 0600);
		/* Release partial acquisition before reporting setup failure. */
		if (descriptors[side][0] < 0) {
			fixture_cleanup();
			return 0;
		}
		owned_files[side] = true;
		descriptors[side][1] = dup(descriptors[side][0]);
		descriptors[side][2] = open(files[side], O_RDWR);
		/* Both descriptor relationships are required for the controlled contention protocol. */
		if (descriptors[side][1] < 0 || descriptors[side][2] < 0) {
			fixture_cleanup();
			return 0;
		}
	}
	return 1;
}

/* Select the separate open for compatibility/contention, the duplicate for shared ownership. */
static int native_slot(int step)
{
	if (step == 10) return -1;
	if (step == 1 || step == 3 || step == 6 || step == 8 || step == 9) return 2;
	if (step == 5 || step == 7) return 1;
	return 0;
}

/* Derive the independent native operation from the protocol step, without Wove flag inputs. */
static int native_operation(int step)
{
	if (step < 2) return LOCK_SH | LOCK_NB;
	if (step == 3 || step == 7 || step == 9) return LOCK_UN;
	if (step == 11) return 0;
	return LOCK_EX | LOCK_NB;
}

/* Expose only the fixture-owned actual descriptor selected for this operation. */
int fixture_descriptor(int step)
{
	const int slot = native_slot(step);
	return slot < 0 ? -1 : descriptors[0][slot];
}

/* Seed errno immediately before each Wove native call. */
void fixture_prepare(void)
{
	errno = EDOM;
}

/* Compare raw status/errno with C and require the intended compatibility/contention sequence. */
int fixture_compare(int step, int actual)
{
	const int actual_errno = errno;
	const int slot = native_slot(step);
	errno = EDOM;
	const int expected = flock(slot < 0 ? -1 : descriptors[1][slot], native_operation(step));
	const int expected_errno = errno;
	if (actual != expected || actual_errno != expected_errno) return 0;
	const int failure = step == 2 || step == 6 || step == 10 || step == 11;
	return expected == (failure ? -1 : 0);
}
