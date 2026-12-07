/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */

#include "out-library.h"
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

/* Compare independent native calls with checked Wove clients, then close every acquired slot once. */
int main(int argc, char **argv)
{
	(void)argv;
	int actual[2] = {-1, -1}, reference[2] = {-1, -1};
	int result = 42, acquired = 0, closed = 0;
	/* A forced first-pair exit covers the partially acquired cleanup prefix. */
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, actual) != 0) {
		result = 1;
		goto cleanup;
	}
	acquired += 2;
	/* No Wove or reference work owns a descriptor beyond this common epilogue. */
	if (argc == 2) { goto cleanup; }
	/* Each route uses its own private pair and identical option transitions. */
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, reference) != 0) {
		result = 2;
		goto cleanup;
	}
	acquired += 2;
	int zero_value = 1;
	errno = EDOM;
	int zero_status = setsockopt(reference[0], SOL_SOCKET, SO_KEEPALIVE, &zero_value, 0);
	int zero_errno = errno;
	/* A present empty Wove view retains the native zero-length result rather than becoming a null query. */
	if (OptionSet(actual[0], zero_value, 0, zero_status, zero_errno) != 42) {
		result = 14;
		goto cleanup;
	}
	/* Initial, enabled, disabled and invalid-descriptor phases retain native values and errors. */
	for (unsigned phase = 0; phase < 4; ++phase) {
		int actual_fd = phase == 3 ? -1 : actual[0];
		int reference_fd = phase == 3 ? -1 : reference[0];
		/* Set the same native integer on disjoint descriptors without a C wrapper. */
		if (phase != 0) {
			int enabled = phase == 2 ? 0 : 1;
			errno = EDOM;
			int expected_status = setsockopt(reference_fd, SOL_SOCKET, SO_KEEPALIVE,
				&enabled, (socklen_t)sizeof(enabled));
			int expected_errno = errno;
			/* The Wove client must preserve raw status/errno and its complete shared input. */
			if (OptionSet(actual_fd, enabled, (uint32_t)sizeof(enabled), expected_status, expected_errno) != 42) {
				result = 3;
				goto cleanup;
			}
			/* Successful setters leave their caller-owned descriptors live. */
			if (phase != 3 && (fcntl(actual_fd, F_GETFD) < 0 || fcntl(reference_fd, F_GETFD) < 0)) {
				result = 4;
				goto cleanup;
			}
		}
		const int names[] = {SO_TYPE, SO_TYPE, SO_TYPE, SO_ERROR, SO_KEEPALIVE};
		const socklen_t capacities[] = {0, (socklen_t)(sizeof(int) - 1),
			(socklen_t)sizeof(int), (socklen_t)sizeof(int), (socklen_t)sizeof(int)};
		/* Short results remain raw bytes; only a complete integer is decoded. */
		for (unsigned test = 0; test < sizeof(names) / sizeof(names[0]); ++test) {
			unsigned char expected[sizeof(int) + 2];
			memset(expected, 0xa5, sizeof(expected));
			socklen_t length = capacities[test];
			errno = EDOM;
			int status = getsockopt(reference_fd, SOL_SOCKET, names[test], expected + 1, &length);
			int observed_errno = errno;
			int32_t observed = 0;
			/* The existing exported-view ABI also supplies the complete guarded reference bytes. */
			if (OptionGet(actual_fd, names[test], (uint32_t)capacities[test], status,
				observed_errno, (uint64_t)length, expected, sizeof(expected), &observed) != WVRT_C_EXPORT_OK || observed != 42) {
				result = 5;
				goto cleanup;
			}
			/* Check untouched suffix bytes against the original input capacity, including zero. */
			for (size_t byte = 1 + capacities[test]; byte < sizeof(expected); ++byte) {
				/* Reference writes may cover only the requested native byte prefix. */
				if (expected[byte] != 0xa5) { result = 6; goto cleanup; }
			}
			/* Native errors stay errors; a successful complete result has its native option meaning. */
			if (phase == 3) {
				/* Invalid calls must preserve all initialized output bytes and the original length. */
				if (status != -1 || observed_errno != EBADF || length != capacities[test]) {
					result = 7;
					goto cleanup;
				}
				/* The full reference image was also compared with Wove's initialized image above. */
				for (size_t byte = 0; byte < sizeof(expected); ++byte) {
					/* Failed calls have no successful returned prefix to decode. */
					if (expected[byte] != 0xa5) { result = 8; goto cleanup; }
				}
			} else if (status != 0) {
				result = 9;
				goto cleanup;
			} else if (length == sizeof(int)) {
				int value;
				memcpy(&value, expected + 1, sizeof(value));
				/* Enabling a native boolean option promises nonzero, not the normalized value one. */
				if ((names[test] == SO_TYPE && value != SOCK_STREAM) ||
					(names[test] == SO_ERROR && value != 0) ||
					(names[test] == SO_KEEPALIVE && ((value != 0) != (phase == 1)))) {
					result = 10;
					goto cleanup;
				}
			}
			/* A completed first Wove getter can return early while both callers still own live pairs. */
			if (argc == 3) { goto cleanup; }
		}
	}
cleanup:
	/* Slots are invalidated before close, and no descriptor allocation occurs before the closed-state query. */
	for (unsigned pair = 0; pair < 2; ++pair) {
		int *slots = pair == 0 ? actual : reference;
		/* Each acquired endpoint contributes one close, including all early failure paths. */
		for (unsigned side = 0; side < 2; ++side) {
			/* Unacquired slots have no native resource to release. */
			if (slots[side] >= 0) {
				int descriptor = slots[side];
				slots[side] = -1;
				/* Failure must not skip cleanup of the remaining live descriptors. */
				if (close(descriptor) != 0) { result = 11; }
				errno = 0;
				/* A closed endpoint must be invalid before any descriptor can be reused. */
				if (fcntl(descriptor, F_GETFD) != -1 || errno != EBADF) { result = 12; }
				++closed;
			}
		}
	}
	/* The same epilogue protects normal, partial-setup, early-work and failed-observation paths. */
	if (closed != acquired || actual[0] != -1 || actual[1] != -1 || reference[0] != -1 || reference[1] != -1) {
		return 13;
	}
	return result;
}
