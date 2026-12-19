/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "oracle.h"
#include <arpa/inet.h>
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static int actual[2] = {-1, -1};
static int reference[2] = {-1, -1};
static int saved_flags[2];
static int closed_count;
static int close_failures;
static int expected_errno;
static unsigned char expected_output[10];
static const unsigned char reference_input[4] = {17, 255, 0, 42};

/* Close one owned descriptor once and verify it is no longer live before any reuse. */
static void close_slot(int *slot)
{
	/* An unacquired slot contributes no close or failure. */
	if (*slot >= 0) {
		int descriptor = *slot;
		*slot = -1;
		/* Every acquired descriptor must close successfully and become invalid. */
		if (close(descriptor) != 0) {
			close_failures++;
		}
		errno = 0;
		/* No operation between close and this query can allocate another descriptor. */
		if (fcntl(descriptor, F_GETFD) != -1 || errno != EBADF) {
			close_failures++;
		}
		closed_count++;
	}
}

/* Release both independent pairs, including partially completed acquisition. */
static void close_pairs(void)
{
	/* Each slot is changed to minus one before another cleanup can observe it. */
	for (int side = 0; side < 2; side++) {
		close_slot(&actual[side]);
		close_slot(&reference[side]);
	}
}

/* Force a setup exit after the first pair and prove both descriptors were released. */
int transfer_partial(void)
{
	/* Failure to acquire a private local pair is a real fixture setup failure. */
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, actual) != 0) {
		close_pairs();
		return 0;
	}
	close_pairs();
	int result = closed_count == 2 && close_failures == 0;
	closed_count = 0;
	return result;
}

/* Acquire disjoint Wove and native-reference streams without names or external peers. */
int transfer_setup(void)
{
	/* Every failure releases whatever the preceding socketpair acquired. */
	if (socketpair(AF_UNIX, SOCK_STREAM, 0, actual) != 0 ||
		socketpair(AF_UNIX, SOCK_STREAM, 0, reference) != 0) {
		close_pairs();
		return 0;
	}
	return 1;
}

/* Lend one descriptor identifier while retaining fixture ownership of both endpoints. */
int transfer_descriptor(int side)
{
	assert(side == 0 || side == 1);
	return actual[side];
}

/* Apply and then restore nonblocking policy only on the two owned receive descriptors. */
int transfer_nonblock(int enable)
{
	int descriptors[2] = {actual[1], reference[1]};
	/* The two calls use the same policy while preserving each original flag word. */
	for (int index = 0; index < 2; index++) {
		/* Only the enabling phase records the original descriptor policy. */
		if (enable) {
			saved_flags[index] = fcntl(descriptors[index], F_GETFL);
			/* Never modify policy after a failed native flag query. */
			if (saved_flags[index] < 0) {
				return 0;
			}
		}
		int flags = saved_flags[index] | (enable ? O_NONBLOCK : 0);
		/* A caller-visible setup failure is followed by closing both owned pairs. */
		if (fcntl(descriptors[index], F_SETFL, flags) != 0) {
			return 0;
		}
	}
	return 1;
}

/* Compare the two portable message flags with the selected native header expressions. */
int transfer_flags(int peek, int waitall)
{
	return peek == MSG_PEEK && waitall == MSG_WAITALL;
}

/* Send independently authored native payload bytes, preserving count, flags and errno. */
ssize_t transfer_native_send(size_t count, int flags, int invalid)
{
	assert(count <= sizeof(reference_input));
	errno = 0;
	ssize_t result = send(invalid ? -1 : reference[0], reference_input, count, flags);
	expected_errno = errno;
	return result;
}

/* Receive through the same bounded prefix of an independently guarded reference buffer. */
ssize_t transfer_native_recv(size_t count, int flags, int invalid)
{
	assert(count <= sizeof(expected_output) - 2);
	memset(expected_output, 0xa5, sizeof(expected_output));
	errno = 0;
	ssize_t result = recv(invalid ? -1 : reference[1], expected_output + 1, count, flags);
	expected_errno = errno;
	return result;
}

/* Return the error snapshot before any later native helper can replace errno. */
int transfer_expected_errno(void)
{
	return expected_errno;
}

/* Compare complete caller storage, including the prefix guard and untouched suffix. */
int transfer_output_matches(const void *output, size_t count)
{
	return count == sizeof(expected_output) && memcmp(output, expected_output, count) == 0;
}

/* End reference writes after queuing data so WAITALL must preserve a short EOF read. */
int transfer_native_shutdown(void)
{
	errno = 0;
	int result = shutdown(reference[0], SHUT_WR);
	expected_errno = errno;
	return result;
}

/* Prove normal and early paths close all four acquired descriptors exactly once. */
int transfer_cleanup(void)
{
	close_pairs();
	return closed_count == 4 && close_failures == 0 &&
		actual[0] == -1 && actual[1] == -1 && reference[0] == -1 && reference[1] == -1;
}

// Queue one loopback peer and transfer only the nonblocking listener to the test.
int transfer_listener(void)
{
	int listener = socket(AF_INET, SOCK_STREAM, 0);
	int peer = -1;
	struct sockaddr_in local = {0};
	socklen_t size = sizeof(local);
	local.sin_family = AF_INET;
	if (inet_pton(AF_INET, "127.0.0.1", &local.sin_addr) != 1) goto fail;
	// The kernel selects an ephemeral port. Neither connect nor accept can block.
	if (listener < 0 || fcntl(listener, F_SETFL, O_NONBLOCK) < 0 ||
	    bind(listener, (struct sockaddr *)&local, size) || listen(listener, 1) ||
	    getsockname(listener, (struct sockaddr *)&local, &size)) goto fail;
	peer = socket(AF_INET, SOCK_STREAM, 0);
	// Wait only for a queued connection on the listener.
	if (peer < 0 || fcntl(peer, F_SETFL, O_NONBLOCK) < 0 ||
	    (connect(peer, (struct sockaddr *)&local, size) && errno != EINPROGRESS)) goto fail;
	struct pollfd pending = {.fd = listener, .events = POLLIN};
	if (poll(&pending, 1, 2000) != 1 || !(pending.revents & POLLIN)) goto fail;
	close(peer);
	return listener;
fail:
	if (peer >= 0) close(peer);
	if (listener >= 0) close(listener);
	return -1;
}
