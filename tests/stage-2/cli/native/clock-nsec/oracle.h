// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <time.h>

static uint64_t nsec_before_value;

// Read the same caller-selected clock immediately before the Wove invocation.
static inline bool nsec_prepare(clockid_t clock) {
    nsec_before_value = clock_gettime_nsec_np(clock);
    errno = 0;
    return nsec_before_value != 0;
}

// Bracket the Wove result with native reads, accepting equal adjacent readings.
static inline bool nsec_observe(clockid_t clock, uint64_t actual) {
    const int actual_errno = errno;
    errno = 0;
    const uint64_t after = clock_gettime_nsec_np(clock);
    const int native_errno = errno;
    return nsec_before_value != 0 && actual != 0 && after != 0
        && nsec_before_value <= actual && actual <= after
        && actual_errno == native_errno;
}

// Supply an invalid value in the native clockid_t representation, without a Wove signedness assumption.
static inline clockid_t nsec_invalid_clock(void) {
    return (clockid_t)-1;
}

// Reset only the fixture's errno before the caller supplies an invalid clock.
static inline void nsec_prepare_failure(void) {
    errno = 0;
}

// Compare the native zero/error pair for the same invalid caller argument.
static inline bool nsec_observe_failure(clockid_t clock, uint64_t actual) {
    const int actual_errno = errno;
    errno = 0;
    const uint64_t expected = clock_gettime_nsec_np(clock);
    const int native_errno = errno;
    return expected == 0 && actual == expected && native_errno != 0
        && actual_errno == native_errno;
}
