// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <mqueue.h>
#include <fcntl.h>
#include <errno.h>
#include <stddef.h>
#include <stdbool.h>

// Expose the native flag through the exact mq_attr field type.
static inline long fixture_nonblock(void) { return O_NONBLOCK; }

// Check the observable descriptor flag and all immutable queue properties.
static inline bool fixture_live(const struct mq_attr *actual, long flags) {
	return actual->mq_flags == flags && actual->mq_maxmsg == 2 && actual->mq_msgsize == 8 && actual->mq_curmsgs == 0;
}

// Construct the native invalid descriptor without guessing its Wove representation.
static inline mqd_t fixture_invalid_queue(void) { return (mqd_t)-1; }

// Seed errno immediately before the invalid native descriptor call.
static inline void fixture_seed(void) { errno = 317; }

// Compare raw failure status and errno using the same null previous-attributes operand.
static inline bool fixture_invalid(int status) {
	int actual_errno = errno;
	struct mq_attr attributes = {0};
	errno = 317;
	int reference = mq_setattr((mqd_t)-1, &attributes, NULL);
	int expected_errno = errno;
	errno = actual_errno;
	return status == reference && actual_errno == expected_errno;
}
