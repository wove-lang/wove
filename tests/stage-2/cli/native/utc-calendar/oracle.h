// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_UTC_CALENDAR_ORACLE_H
#define WOVE_UTC_CALENDAR_ORACLE_H
#include <errno.h>
#include <stdbool.h>
#include <time.h>

static struct tm utc_expected_calendar;
static time_t utc_expected_time;
static int utc_expected_errno;

// Independently initialize complete native storage, including extension fields, for a UTC leap day.
static inline struct tm utc_leap_seed(void) {
 return (struct tm){.tm_sec=0,.tm_min=0,.tm_hour=12,.tm_mday=29,.tm_mon=1,.tm_year=100,
  .tm_wday=-1,.tm_yday=-1,.tm_isdst=-1};
}

// Carry excess seconds across minutes, day and year without relying on the ambient timezone.
static inline struct tm utc_rollover_seed(void) {
 return (struct tm){.tm_sec=61,.tm_min=59,.tm_hour=23,.tm_mday=31,.tm_mon=11,.tm_year=99,
  .tm_wday=-1,.tm_yday=-1,.tm_isdst=-1};
}

// This valid UTC instant has the native minus-one time_t value on the supported POSIX targets.
static inline struct tm utc_minus_one_seed(void) {
 return (struct tm){.tm_sec=59,.tm_min=59,.tm_hour=23,.tm_mday=31,.tm_mon=11,.tm_year=69,
  .tm_wday=-1,.tm_yday=-1,.tm_isdst=-1};
}

// Run the actual UTC API on a separately initialized reference record and seed errno for the Wove call.
static inline void utc_prepare(struct tm input) {
 utc_expected_calendar = input;
 errno = EDOM;
 utc_expected_time = timegm(&utc_expected_calendar);
 utc_expected_errno = errno;
 errno = EDOM;
}

// Keep case preparation named rather than adding an operation selector.
static inline void utc_prepare_leap(void) { utc_prepare(utc_leap_seed()); }

// Prepare the independent normalization reference.
static inline void utc_prepare_rollover(void) { utc_prepare(utc_rollover_seed()); }

// Prepare the independent valid-minus-one reference.
static inline void utc_prepare_minus_one(void) { utc_prepare(utc_minus_one_seed()); }

// Prove the fixture exercises a valid minus-one instant rather than classifying every minus-one as failure.
static inline bool utc_expected_minus_one(void) {
 return utc_expected_time == (time_t)-1 && utc_expected_errno != EOVERFLOW;
}

// Compare all nine defined standard fields, never padding or native extension pointers.
static inline bool utc_same_fields(const struct tm *left, const struct tm *right) {
 return left->tm_sec == right->tm_sec && left->tm_min == right->tm_min &&
  left->tm_hour == right->tm_hour && left->tm_mday == right->tm_mday &&
  left->tm_mon == right->tm_mon && left->tm_year == right->tm_year &&
  left->tm_wday == right->tm_wday && left->tm_yday == right->tm_yday &&
  left->tm_isdst == right->tm_isdst;
}

// Snapshot errno before any other native work and read the caller's normalized record after its loan ends.
static inline bool utc_observe(const struct tm *calendar, time_t result) {
 int actual_errno = errno;
 return result == utc_expected_time && actual_errno == utc_expected_errno &&
  utc_same_fields(calendar, &utc_expected_calendar);
}
#endif
