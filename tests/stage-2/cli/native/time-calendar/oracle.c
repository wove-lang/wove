// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include "oracle.h"
#include <errno.h>
#include <locale.h>
#include <string.h>

static struct tm expected_calendar;
static time_t expected_time;
static int expected_errno;
static const char *actual_output;
static size_t output_length;
static size_t output_start;
static size_t output_capacity;
static size_t expected_length;
static bool format_succeeded;
static char expected_output[80];
#if defined(WOVE_CAL_PARSE)
static char *expected_parse_pointer;
#endif
#if defined(WOVE_CAL_ASCII)
static char *expected_ascii_pointer;
#endif
#if defined(WOVE_CAL_CTIME)
static char *expected_ctime_pointer;
#endif

// Select a standard C locale; both reference and actual calls retain the same ambient timezone.
bool calendar_setup(void) { return setlocale(LC_ALL, "C") != NULL; }

// Supply leap-day, normalization and a native representable-minus-one calendar without guessing epoch layout.
struct tm calendar_seed(uint32_t index) {
 struct tm result = {.tm_sec = 0, .tm_min = 0, .tm_hour = 12, .tm_mday = 29,
  .tm_mon = 1, .tm_year = 100, .tm_wday = 0, .tm_yday = 0, .tm_isdst = -1};
 // This input requires carry across seconds, minutes, day and year during normalization.
 if (index == 1) {
  result.tm_sec = 61;
  result.tm_min = 59;
  result.tm_hour = 23;
  result.tm_mday = 31;
  result.tm_mon = 11;
  result.tm_year = 99;
 }
 // Copy the standard static result immediately inside this isolated fixture before any later calendar call.
 if (index == 2) {
  const time_t minus_one = (time_t)-1;
  const struct tm *local = localtime(&minus_one);
  // Platforms unable to represent that instant retain the ordinary valid seed instead.
  if (local != NULL) { result = *local; }
 }
 return result;
}

// Derive valid positive calendar instants without guessing the native time_t width or epoch representation.
time_t calendar_seed_time(uint32_t index) {
 struct tm calendar = calendar_seed(index);
 return mktime(&calendar);
}

// Project only named public fields; native padding and extension storage are never byte snapshots.
int32_t calendar_field(const struct tm *calendar, uint32_t index) {
 // The finite field list is the authored standard record surface, not a header parser or layout guess.
 switch (index) {
  case 0: return calendar->tm_sec;
  case 1: return calendar->tm_min;
  case 2: return calendar->tm_hour;
  case 3: return calendar->tm_mday;
  case 4: return calendar->tm_mon;
  case 5: return calendar->tm_year;
  case 6: return calendar->tm_wday;
  case 7: return calendar->tm_yday;
  default: return calendar->tm_isdst;
 }
}

// Compare all standard field values while tolerating native extension fields and padding.
static bool same_calendar(const struct tm *left, const struct tm *right) {
 // Every listed public member must survive both native output and Wove field projection.
 for (uint32_t index = 0; index < 9; ++index) {
  if (calendar_field(left, index) != calendar_field(right, index)) { return false; }
 }
 return true;
}

// Compute the native local-time result and normalized record before mutably borrowing the original.
void calendar_prepare_mktime(const struct tm *calendar) {
 expected_calendar = *calendar;
 errno = EDOM;
 expected_time = mktime(&expected_calendar);
 expected_errno = errno;
 errno = EDOM;
}

// Preserve the complete native time_t result, errno and all normalized public fields.
bool calendar_observe_mktime(const struct tm *calendar, time_t result) {
 const int actual_errno = errno;
 return result == expected_time && actual_errno == expected_errno &&
  same_calendar(calendar, &expected_calendar);
}

// Save only fixture-owned guard storage and derive the native reference under the same operands.
bool calendar_prepare_format(const struct tm *calendar, const char *format,
 const char *output, size_t length, size_t start, size_t capacity) {
 // Bound the independent oracle's fixed owned capacity before any native output call.
 if (length > sizeof expected_output || start > length || capacity > length - start) {
  return false;
 }
 actual_output = output;
 output_length = length;
 output_start = start;
 output_capacity = capacity;
 memcpy(expected_output, output, length);
 errno = EDOM;
 expected_length = strftime(expected_output + start, capacity, format, calendar);
 expected_errno = errno;
 format_succeeded = expected_length != 0 || (format[0] == 0 && capacity != 0);
 errno = EDOM;
 return true;
}

// Check only actual string bytes on success and guards outside the passed extent on every outcome.
bool calendar_observe_format(size_t result) {
 const int actual_errno = errno;
 const size_t after = output_start + output_capacity;
 return result == expected_length && actual_errno == expected_errno &&
  memcmp(actual_output, expected_output, output_start) == 0 &&
  memcmp(actual_output + after, expected_output + after, output_length - after) == 0 &&
  (!format_succeeded || memcmp(actual_output + output_start,
    expected_output + output_start, expected_length + 1) == 0);
}

// Exercise the native-width bound without assuming size_t is a particular Wove integer width.
size_t calendar_max_capacity(void) { return SIZE_MAX; }

#if defined(WOVE_CAL_PARSE)
// Parse into a complete initialized copy and retain only the original text's native pointer identity.
void calendar_prepare_parse(const struct tm *calendar, const char *text, const char *format) {
 expected_calendar = *calendar;
 errno = EDOM;
 expected_parse_pointer = strptime(text, format, &expected_calendar);
 expected_errno = errno;
 errno = EDOM;
}

// Compare native stopping/null identity and partial public field updates without inventing a position API.
bool calendar_observe_parse(const struct tm *calendar, char *result) {
 const int actual_errno = errno;
 return result == expected_parse_pointer && actual_errno == expected_errno &&
  same_calendar(calendar, &expected_calendar);
}

// Observe a surviving result after the unrelated calendar has been mutably reused.
bool calendar_parse_pointer(char *result) { return result == expected_parse_pointer; }
#endif

#if defined(WOVE_CAL_ASCII)
// Evaluate the compatibility function only for its valid 26-character native domain and original output.
bool calendar_prepare_ascii(const struct tm *calendar, const char *output,
 size_t length, size_t start) {
 // Both independent writes stay inside the authored fixture allocation and native minimum extent.
 if (length > sizeof expected_output || start > length || length - start < 26) {
  return false;
 }
 actual_output = output;
 output_length = length;
 output_start = start;
 memcpy(expected_output, output, length);
 errno = EDOM;
 char *returned = asctime_r(calendar, expected_output + start);
 expected_errno = errno;
 expected_ascii_pointer = returned == NULL ? NULL : (char *)output + start;
 errno = EDOM;
 return returned == NULL || returned == expected_output + start;
}

// Compare exact native result identity, errno, defined text and the untouched surrounding guard bytes.
bool calendar_observe_ascii(char *result) {
 const int actual_errno = errno;
 return result == expected_ascii_pointer && actual_errno == expected_errno &&
  (result == NULL || memcmp(actual_output, expected_output, output_length) == 0);
}

// Observe the output-derived result after the call-scoped calendar input is reused.
bool calendar_ascii_pointer(char *result) { return result == expected_ascii_pointer; }
#endif

#if defined(WOVE_CAL_CTIME)
// Compare the compatibility API only inside its defined time/26-character domain and original output extent.
bool calendar_prepare_ctime(const time_t *timer, const char *output,
 size_t length, size_t start) {
 // Bound the oracle's real allocation and require the complete native minimum before either write.
 if (length > sizeof expected_output || start > length || length - start < 26) {
  return false;
 }
 actual_output = output;
 output_length = length;
 output_start = start;
 memcpy(expected_output, output, length);
 errno = EDOM;
 char *returned = ctime_r(timer, expected_output + start);
 expected_errno = errno;
 expected_ctime_pointer = returned == NULL ? NULL : (char *)output + start;
 errno = EDOM;
 return returned == NULL || returned == expected_output + start;
}

// Preserve actual pointer/null, errno, defined successful text and guards without promising failed output contents.
bool calendar_observe_ctime(char *result) {
 const int actual_errno = errno;
 const size_t after = output_start + 26;
 return result == expected_ctime_pointer && actual_errno == expected_errno &&
  memcmp(actual_output, expected_output, output_start) == 0 &&
  memcmp(actual_output + after, expected_output + after, output_length - after) == 0 &&
  (result == NULL || memcmp(actual_output + output_start, expected_output + output_start, 26) == 0);
}

// The result still denotes the original output after its unrelated scalar input is overwritten.
bool calendar_ctime_pointer(char *result) { return result == expected_ctime_pointer; }
#endif

#if defined(WOVE_CAL_CONVERSION)
static const time_t *conversion_input;
static const struct tm *conversion_output;
static struct tm *expected_conversion_pointer;

// Native conversion owns the range of time_t; no assumed width or required overflow outcome is imposed.
time_t calendar_conversion_time(uint32_t index) {
 // This native integer conversion supplies a boundary candidate, whose actual result may succeed or fail.
 if (index == 2) { return (time_t)INT64_MAX; }
 return calendar_seed_time(index);
}

// Compute the reference from the same input and initialized output under the same ambient timezone and flags.
void calendar_prepare_conversion(const time_t *timer, const struct tm *output) {
 conversion_input = timer;
 conversion_output = output;
 expected_time = *timer;
 expected_calendar = *output;
 errno = EDOM;
#if defined(WOVE_CAL_LOCAL)
 struct tm *returned = localtime_r(timer, &expected_calendar);
#else
 struct tm *returned = gmtime_r(timer, &expected_calendar);
#endif
 expected_errno = errno;
 expected_conversion_pointer = returned == NULL ? NULL : (struct tm *)output;
 errno = EDOM;
}

// Compare real pointer/null and errno first; failed record contents have no invented comparison contract.
bool calendar_observe_conversion(struct tm *result) {
 const int actual_errno = errno;
 return result == expected_conversion_pointer && actual_errno == expected_errno &&
  *conversion_input == expected_time &&
  (result == NULL || same_calendar(conversion_output, &expected_calendar));
}

// Retiring or overwriting the unrelated time scalar must not change the retained output pointer.
bool calendar_conversion_pointer(struct tm *result) { return result == expected_conversion_pointer; }

// Only a successful native conversion permits the caller's subsequent standard-field comparisons.
bool calendar_conversion_succeeded(void) { return expected_conversion_pointer != NULL; }

// Expose the successful reference's named fields without comparing padding or platform extensions.
int32_t calendar_conversion_field(uint32_t index) { return calendar_field(&expected_calendar, index); }
#endif
