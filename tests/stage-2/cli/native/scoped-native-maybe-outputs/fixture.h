// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_SCOPED_NATIVE_MAYBE_OUTPUTS_H
#define WOVE_SCOPED_NATIVE_MAYBE_OUTPUTS_H
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
static int32_t fixture_evaluations;
// A real unrelated native producer supplies the original initialized pointer.
static inline char *fixture_first(const char *input) { return (char *)input; }
// A distinct marked nominal producer shares only the native representation.
static inline char *fixture_other(const char *input) { return (char *)input; }
// An equivalent unmarked producer protects against capability laundering.
static inline char *fixture_raw(const char *input) { return (char *)input; }
// Return the same status on both write and no-write paths, independently of the output policy.
static inline int32_t fixture_maybe(const char *input, char **out, int32_t write) {
    if (out != NULL && write != 0) { *out = (char *)input + 1; }
    return 42;
}
// Required maybe-write destinations retain the same actual pointer ABI.
static inline int32_t fixture_required(const char *input, char **out, int32_t write) { return fixture_maybe(input, out, write); }
// An always-write native control retains its stronger guarantee for every present normal return.
static inline int32_t fixture_always(const char *input, char **out) {
    if (out != NULL) { *out = (char *)input + 1; }
    return 42;
}
// Separate possible destinations share a source without sharing their physical slots.
static inline int32_t fixture_two(const char *input, char **one, char **two, int32_t write) {
    if (write != 0) { *one = (char *)input; *two = (char *)input + 1; }
    return 42;
}
// Distinct semantic guarantees do not make aliased physical addresses disjoint.
static inline int32_t fixture_mixed(const char *input, char **one, char **two, int32_t write) {
    *one = (char *)input;
    if (write != 0) { *two = (char *)input + 1; }
    return 42;
}
// Output-first order exposes a later attempted read of an exclusively leased slot.
static inline int32_t fixture_order(char **out, char *input, int32_t write) {
    if (write != 0) { *out = input; }
    return 42;
}
// Native by-value source preparation preserves its complete original opaque lenders.
static inline int32_t fixture_scoped(char *input, char **out, int32_t write) {
    if (write != 0) { *out = input; }
    return 42;
}
// Count only the application source helper's real evaluation.
static inline int32_t fixture_tick(void) { return ++fixture_evaluations; }
// Observe exact original pointer identity and a native byte at a known fixture offset.
static inline int32_t fixture_at(char *cursor, const uint8_t *input, uint32_t length, uint32_t offset) {
    return offset < length && cursor == (char *)input + offset && *cursor == (char)input[offset] ? 42 : 1;
}
// Observe actual source evaluation count independently of output presence.
static inline int32_t fixture_count(int32_t expected) { return fixture_evaluations == expected ? 42 : 1; }
// Compare the directly observed Wove strtol call with the same actual native API and caller arguments.
static inline int32_t fixture_strtol_observe(long observed, int32_t observed_errno, char *end, char *old,
    const uint8_t *input, uint32_t length, int32_t base, int32_t kind) {
    int saved_errno = errno;
    char *expected_end = old;
    errno = 0;
    long expected = strtol((const char *)input, &expected_end, base);
    int expected_errno = errno;
    errno = saved_errno;
    if (observed != expected || observed_errno != expected_errno || end != expected_end) { return 1; }
    if (kind == 1) { return observed == 42 && observed_errno == 0 && end == (char *)input + 2 ? 42 : 2; }
    if (kind == 2) { return observed == 0 && end == (char *)input ? 42 : 3; }
    if (kind == 3) { return observed == LONG_MAX && observed_errno == ERANGE && end == (char *)input + length - 1 ? 42 : 4; }
    return 6;
}
// Invalid bases leave end-pointer contents unspecified; compare only defined native observations, never read either end slot.
static inline int32_t fixture_strtol_invalid(long observed, int32_t observed_errno, char *old,
    const uint8_t *input, uint32_t length, int32_t base) {
    (void)length;
    int saved_errno = errno;
    char *native_end = old;
    errno = 0;
    long expected = strtol((const char *)input, &native_end, base);
    int expected_errno = errno;
    errno = saved_errno;
    return observed == expected && observed_errno == expected_errno && expected == 0 && expected_errno == EINVAL ? 42 : 1;
}
// A real null endptr preserves the initialized caller value and the native scalar/error result.
static inline int32_t fixture_strtol_absent(long observed, int32_t observed_errno, char *current, char *old,
    const uint8_t *input, uint32_t length, int32_t base) {
    (void)length;
    int saved_errno = errno;
    errno = 0;
    long expected = strtol((const char *)input, NULL, base);
    int expected_errno = errno;
    errno = saved_errno;
    return observed == expected && observed_errno == expected_errno && current == old ? 42 : 1;
}
#endif
