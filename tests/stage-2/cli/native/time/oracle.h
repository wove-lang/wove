// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_STANDARD_TIME_ORACLE_H
#define WOVE_STANDARD_TIME_ORACLE_H
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static double (*volatile difference_reference)(time_t, time_t) = difftime;
static time_t (*volatile calendar_reference)(time_t *) = time;
static int (*volatile stamp_reference)(struct timespec *, int) = timespec_get;
static const int64_t difference_inputs[8][2] = {
 {0, 0}, {1, 0}, {-1, 1}, {INT64_C(8589934593), 17},
 {INT64_C(9007199254740993), INT64_C(9007199254740992)},
 {-INT64_C(9007199254740993), 17}, {INT64_MAX, 0}, {INT64_MAX, INT64_MIN}
};
typedef struct fixture_time_context {
 int saved_errno;
 unsigned char differences[8][2][2], calendars[2][2], stamps[2][2], resolutions[2][2][2];
 uint32_t difference_count, calendar_count, stamp_count, resolution_count;
} fixture_time_context;
static uint32_t time_drops;
static bool time_bad;

// Every private owner restores its entry status after releasing its complete backing.
static inline void fixture_time_drop(fixture_time_context *context)
{
 if (context == NULL) { return; }
 int saved_errno = context->saved_errno;
 ++time_drops;
 free(context);
 errno = saved_errno;
}

// Distinguish an intentional partial setup failure from a real allocation failure.
static inline fixture_time_context *fixture_time_new(uint32_t fail)
{
 int saved_errno = errno;
 fixture_time_context *context = calloc(1, sizeof(*context));
 // Unexpected allocation failure cannot masquerade as the forced cleanup case.
 if (context == NULL) {
  time_bad = true;
  errno = saved_errno;
  return NULL;
 }
 context->saved_errno = saved_errno;
 // The forced failure releases an initialized prefix through the same owner destructor.
 if (fail != 0) {
  fixture_time_drop(context);
  return NULL;
 }
 errno = saved_errno;
 return context;
}

// Keep status seeds explicit and identical for the Wove call and separate native reference.
static inline int fixture_time_errno(uint32_t seed)
{
 return seed == 0 ? EDOM : ERANGE;
}

// Native aliases carry full-width initialized sentinels without a builtin integer intermediary.
static inline time_t fixture_time_initial(uint32_t seed)
{
 return seed == 0 ? (time_t)INT64_C(8589934593) : (time_t)-INT64_C(9007199254740993);
}

// Invalid initial nanoseconds make a successful write observable without assumptions about calendar seconds.
static inline long fixture_time_nanoseconds(uint32_t seed)
{
 return seed == 0 ? -19L : -23L;
}

// Supply the deterministic native input corpus, including the full signed time_t difference range.
static inline time_t fixture_time_input(uint32_t index, uint32_t direction, bool right)
{
 if (index >= 8u || direction > 1u) { abort(); }
 return (time_t)difference_inputs[index][(right ? 1u : 0u) ^ direction];
}

// Set status only after all inputs and initialized output storage have been prepared.
static inline void fixture_time_prepare(fixture_time_context *context, uint32_t seed)
{
 if (context == NULL || seed > 1u) { abort(); }
 errno = fixture_time_errno(seed);
}

// Compare the transported double bits and status with a separate native operation, never integer subtraction.
static inline bool fixture_time_difference(fixture_time_context *context, uint32_t index,
 uint32_t direction, uint32_t seed, double actual)
{
 if (index >= 8u || direction > 1u || seed > 1u || context->differences[index][direction][seed] != 0) { return false; }
 int actual_errno = errno;
 errno = fixture_time_errno(seed);
 double expected = difference_reference(fixture_time_input(index, direction, false), fixture_time_input(index, direction, true));
 int expected_errno = errno;
 errno = actual_errno;
 if (memcmp(&actual, &expected, sizeof(actual)) != 0 || actual_errno != expected_errno) { return false; }
 context->differences[index][direction][seed] = 1;
 ++context->difference_count;
 return true;
}

// Both queries check their own same-call return/output identity; separate clock readings may advance or change.
static inline bool fixture_time_calendar(fixture_time_context *context, bool present,
 uint32_t seed, time_t output, time_t actual)
{
 if (seed > 1u || context->calendars[present][seed] != 0) { return false; }
 int actual_errno = errno;
 time_t reference_output = fixture_time_initial(seed);
 errno = fixture_time_errno(seed);
 time_t reference = calendar_reference(present ? &reference_output : NULL);
 int reference_errno = errno;
 errno = actual_errno;
 // Success and the native error sentinel remain distinct without comparing separate successful values.
 if ((present && (output != actual || reference_output != reference)) ||
  ((actual == (time_t)-1) != (reference == (time_t)-1)) || actual_errno != reference_errno) {
  return false;
 }
 context->calendars[present][seed] = 1;
 ++context->calendar_count;
 return true;
}

// The public base constant must remain the original positive C int expression.
static inline bool fixture_time_base(int32_t value)
{
 return value == TIME_UTC && value > 0;
}

// Observe real UTC field validity or the exact native effects on unsupported-base initialized output.
static inline bool fixture_time_stamp(fixture_time_context *context, uint32_t kind,
 uint32_t seed, const struct timespec *actual, int32_t status)
{
 if (kind > 1u || seed > 1u || context->stamps[kind][seed] != 0) { return false; }
 int actual_errno = errno;
 struct timespec expected = {fixture_time_initial(seed), fixture_time_nanoseconds(seed)};
 int base = kind == 0 ? TIME_UTC : 0;
 errno = fixture_time_errno(seed);
 int expected_status = stamp_reference(&expected, base);
 int expected_errno = errno;
 errno = actual_errno;
 if (status != expected_status || actual_errno != expected_errno) { return false; }
 // Calendar readings need valid fields, not equality or monotonicity between the two native calls.
 if (kind == 0 && status != 0) {
  if (actual->tv_nsec < 0 || actual->tv_nsec >= 1000000000L || expected.tv_nsec < 0 || expected.tv_nsec >= 1000000000L) { return false; }
 } else {
  if (actual->tv_sec != expected.tv_sec || actual->tv_nsec != expected.tv_nsec) { return false; }
 }
 context->stamps[kind][seed] = 1;
 ++context->stamp_count;
 return true;
}

// Completion checks require each finite case once; early return still follows one actual native call.
static inline bool fixture_time_complete(const fixture_time_context *context, uint32_t family, bool early)
{
 // Resolution-only owners never run the scalar/calendar/sampling family.
 if (family != 0) {
  return context->difference_count == 0 && context->calendar_count == 0 && context->stamp_count == 0 &&
   context->resolution_count == (early ? 1u : 8u);
 }
 return context->resolution_count == 0 && context->difference_count == (early ? 1u : 32u) &&
  context->calendar_count == (early ? 0u : 4u) && context->stamp_count == (early ? 0u : 4u);
}

// The caller observes destruction after partial setup, complete runs and early returns.
static inline bool fixture_time_clean(uint32_t drops)
{
 return !time_bad && time_drops == drops;
}

#ifdef WOVE_TEST_TIME_RESOLUTION
#include "resolution.h"
#endif
#endif
