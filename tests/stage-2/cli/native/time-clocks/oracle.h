// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_CLOCK_CONTROLS_ORACLE_H
#define WOVE_CLOCK_CONTROLS_ORACLE_H
#include <stdbool.h>
#include <stdint.h>
#include <errno.h>
#include <time.h>
#include <unistd.h>

static int (*volatile resolution_reference)(clockid_t, struct timespec *) = clock_getres;
static int (*volatile setting_reference)(clockid_t, const struct timespec *) = clock_settime;
static int (*volatile sleep_reference)(const struct timespec *, struct timespec *) = nanosleep;

/* Compare each public selector with the actual native expression, not a guessed encoding. */
static inline int32_t fixture_clock_value(uint32_t index) {
    /* Each branch belongs to one explicit item in the Wove fixture. */
    switch (index) {
    case 0: return CLOCK_REALTIME;
    case 1: return CLOCK_PROCESS_CPUTIME_ID;
    case 2: return CLOCK_THREAD_CPUTIME_ID;
    default: return -1;
    }
}

/* Give the Wove call and its independent native reference the same initial errno. */
static inline void fixture_clock_prepare(void) { errno = EDOM; }

/* Query only native resolution; no equality between advancing clock readings is assumed. */
static inline bool fixture_clock_resolution(clockid_t clock, const struct timespec *actual,
        int32_t status, int32_t saved_errno, bool present) {
    struct timespec expected = {.tv_sec = -7, .tv_nsec = -11};
    errno = EDOM;
    int result = resolution_reference(clock, present ? &expected : NULL);
    int error = errno;
    if (result != status || error != saved_errno) { return false; }
    if (status != 0 || !present) { return true; }
    return expected.tv_sec == actual->tv_sec && expected.tv_nsec == actual->tv_nsec;
}

/* CLOCK_MONOTONIC cannot be set, so neither the Wove call nor this control changes a clock. */
static inline bool fixture_clock_setting(const struct timespec *input, int32_t status, int32_t saved_errno) {
    errno = EDOM;
    int expected = setting_reference(CLOCK_MONOTONIC, input);
    int error = errno;
    return status == -1 && expected == status && error == saved_errno;
}

/* Zero durations and invalid nanoseconds exercise native status without timing thresholds. */
static inline bool fixture_clock_sleep(const struct timespec *input, int32_t status,
        int32_t saved_errno, bool present) {
    struct timespec remaining = {.tv_sec = -7, .tv_nsec = -11};
    errno = EDOM;
    int expected = sleep_reference(input, present ? &remaining : NULL);
    int error = errno;
    return expected == status && error == saved_errno;
}

/* The Linux-only fixture selects the actual APIs; Darwin cases retain their native absence. */
#ifdef __linux__
static int (*volatile cpu_reference)(pid_t, clockid_t *) = clock_getcpuclockid;
static int (*volatile clock_sleep_reference)(clockid_t, int, const struct timespec *, struct timespec *) = clock_nanosleep;

/* A returned identifier has native value identity and confers no ownership over its process. */
static inline bool fixture_cpu_clock(pid_t pid, clockid_t actual, int32_t status, int32_t saved_errno) {
    clockid_t expected = 0;
    errno = EDOM;
    int result = cpu_reference(pid, &expected);
    int error = errno;
    return result == status && error == saved_errno && (status != 0 || expected == actual);
}

/* Preserve the native flag expression without substituting a common numeric value. */
static inline int32_t fixture_clock_absolute(void) { return TIMER_ABSTIME; }

/* A zero relative interval or expired absolute deadline cannot impose a timing requirement. */
static inline bool fixture_clock_nanosleep(clockid_t clock, int32_t flags, const struct timespec *input,
        int32_t status, int32_t saved_errno, bool present) {
    struct timespec remaining = {.tv_sec = -7, .tv_nsec = -11};
    errno = EDOM;
    int expected = clock_sleep_reference(clock, flags, input, present ? &remaining : NULL);
    int error = errno;
    return expected == status && error == saved_errno;
}
#endif
#endif
