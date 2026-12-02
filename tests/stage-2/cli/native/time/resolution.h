// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_STANDARD_RESOLUTION_ORACLE_H
#define WOVE_STANDARD_RESOLUTION_ORACLE_H
static int (*volatile resolution_reference)(struct timespec *, int) = timespec_getres;

// Resolution stays constant for one native base, so compare both fields and the raw nullable-query status.
static inline bool fixture_time_resolution(fixture_time_context *context, bool present,
 uint32_t kind, uint32_t seed, const struct timespec *actual, int32_t status)
{
 if (kind > 1u || seed > 1u || context->resolutions[present][kind][seed] != 0) { return false; }
 int actual_errno = errno;
 struct timespec expected = {fixture_time_initial(seed), fixture_time_nanoseconds(seed)};
 int base = kind == 0 ? TIME_UTC : 0;
 errno = fixture_time_errno(seed);
 int expected_status = resolution_reference(present ? &expected : NULL, base);
 int expected_errno = errno;
 errno = actual_errno;
 // Initialized fields also make unsupported-base and null-output effects observable without invented guarantees.
 if (status != expected_status || actual_errno != expected_errno ||
  actual->tv_sec != expected.tv_sec || actual->tv_nsec != expected.tv_nsec) {
  return false;
 }
 context->resolutions[present][kind][seed] = 1;
 ++context->resolution_count;
 return true;
}
#endif
