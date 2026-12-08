// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <mqueue.h>
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>

// Preserve a native count whose high bits must not be narrowed before the shared extent check.
static inline size_t transfer_huge_count(void) { return (size_t)-1; }

// Compare the native result, priority, payload prefix, untouched suffix and both physical guards.
static inline bool transfer_received(ssize_t result, unsigned int priority,
	const unsigned char *output, size_t storage, unsigned int length, unsigned int wanted_priority) {
	static const unsigned char message[8] = {17, 0, 255, 42, 93, 0, 5, 8};
	// Only fixture-owned bounded message lengths may index the independent native expectation.
	if (storage != 10 || length > sizeof message || result != (ssize_t)length || priority != wanted_priority) {
		return false;
	}
	// The writable Wove loan excludes both original owner boundary bytes.
	if (output[0] != 165 || output[9] != 165) {
		return false;
	}
	// A short or zero-length message leaves every remaining output byte untouched.
	for (size_t index = 0; index < sizeof message; ++index) {
		unsigned char expected = index < length ? message[index] : 165;
		// Check data bytes including embedded zero and non-ASCII values without treating them as text.
		if (output[index + 1] != expected) {
			return false;
		}
	}
	return true;
}

// Repeat only an expected failing send; native errors leave this controlled queue state unchanged.
static inline bool transfer_failed_send(mqd_t queue, const unsigned char *input, size_t count,
	unsigned int priority, int result, int error, int wanted_error) {
	// Never perform another operation after an unexpected successful transfer.
	if (result != -1 || error != wanted_error) {
		return false;
	}
	errno = 0;
	int reference = mq_send(queue, (const char *)input, count, priority);
	int reference_error = errno;
	return reference == result && reference_error == error;
}

// Compare a failed receive with a disjoint native buffer and priority slot under identical queue state.
static inline bool transfer_failed_receive(mqd_t queue, const unsigned char *output, size_t storage,
	size_t capacity, unsigned int priority, ssize_t result, int error, int wanted_error) {
	// Keep the reference call inside its own fixed buffer even if the Wove fixture is wrong.
	if (storage != 10 || capacity > 8 || result != -1 || error != wanted_error) {
		return false;
	}
	unsigned char reference[10];
	memset(reference, 165, sizeof reference);
	unsigned int reference_priority = 999;
	errno = 0;
	ssize_t reference_result = mq_receive(queue, (char *)reference + 1, capacity, &reference_priority);
	int reference_error = errno;
	return reference_result == result && reference_error == error && reference_priority == priority &&
		memcmp(reference, output, sizeof reference) == 0;
}

// Verify removal without unlinking or changing an object which the fixture did not create.
static inline bool transfer_removed(const char *name) {
	errno = 0;
	mqd_t descriptor = mq_open(name, O_RDWR | O_NONBLOCK);
	int error = errno;
	// A failed cleanup must still close the temporary verification descriptor.
	if (descriptor != (mqd_t)-1) {
		mq_close(descriptor);
		return false;
	}
	return error == ENOENT;
}
