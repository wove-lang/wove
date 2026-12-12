// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_STDLIB_OBSERVERS_ORACLE_H
#define WOVE_STDLIB_OBSERVERS_ORACLE_H
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#ifdef WOVE_TEST_GETPROGNAME
// Compare the native absence branch without manufacturing a null getter result.
static inline bool fixture_name_absent(void) { return getprogname() == NULL; }
// Compare the actual in-process bytes without assuming a fixed program name.
static inline bool fixture_name_matches(const unsigned char *bytes, uint32_t count) {
 const char *name = getprogname();
 return name != NULL && strlen(name) == count && (count == 0 || memcmp(name, bytes, count) == 0);
}
#endif
#ifdef WOVE_TEST_GETLOADAVG
// Compare native sample count and valid reported values, while protecting both sides of the original three-slot window.
static inline bool fixture_loadavg_valid(const double *data, int count, int result) {
 int maximum = count < 0 || count > 3 ? 3 : count;
 if (result < -1 || result > maximum || data[0] != -777.25 || data[4] != -777.25) { return false; }
 // Dynamic loads are validated only in the successful prefix, never compared to exact changing values.
 for (int i = 0; i < result; ++i) { if (!isfinite(data[i + 1]) || data[i + 1] < 0) { return false; } }
 // Even a native failure cannot access beyond the authored request's maximum window.
 for (int i = maximum; i < 3; ++i) { if (data[i + 1] != -777.25) { return false; } }
 return true;
}
// Darwin's measured negative request is bounded by three; do not extend that valid-input observation to other native implementations.
static inline bool fixture_negative_request(void) {
#if defined(__APPLE__)
 return true;
#else
 return false;
#endif
}
#endif
#endif
