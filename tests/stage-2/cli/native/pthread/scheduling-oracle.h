/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_PTHREAD_SCHEDULING_ORACLE_H
#define WOVE_PTHREAD_SCHEDULING_ORACLE_H
#include <errno.h>
#include <stdbool.h>
#include <pthread.h>
#include <sched.h>
#include <string.h>

static int scheduling_policy;
static struct sched_param scheduling_parameters;
static int scheduling_get_status;
static int scheduling_get_errno;
static int scheduling_set_status;
static int scheduling_set_errno;

/* Observe independent output addresses without guessing native widths or padding. */
static inline bool scheduling_independent(const int *policy,
                                         const struct sched_param *parameters) {
 return (const void *)policy != (const void *)parameters;
}

/* Save only the live caller's existing settings; no new policy is selected. */
static inline bool scheduling_prepare(void) {
 memset(&scheduling_parameters, 0, sizeof scheduling_parameters);
 errno = EDOM;
 scheduling_get_status = pthread_getschedparam(pthread_self(), &scheduling_policy,
                                              &scheduling_parameters);
 scheduling_get_errno = errno;
 return scheduling_get_status == 0;
}

/* Compare semantic outputs only after a successful query, preserving raw errno. */
static inline bool scheduling_matches_get(int policy, const struct sched_param *parameters,
                                         int status, int observed_errno) {
 return status == scheduling_get_status && observed_errno == scheduling_get_errno &&
        (status != 0 || (policy == scheduling_policy &&
         parameters->sched_priority == scheduling_parameters.sched_priority));
}

/* Confirm that a reapplication or rejected request left the current settings intact. */
static inline bool scheduling_unchanged(void) {
 int policy;
 struct sched_param parameters;
 int status = pthread_getschedparam(pthread_self(), &policy, &parameters);
 return status == 0 && policy == scheduling_policy &&
        parameters.sched_priority == scheduling_parameters.sched_priority;
}

/* Reapply the saved settings or submit an invalid policy, never a different valid one. */
static inline bool scheduling_prepare_set(bool invalid) {
 errno = EDOM;
 scheduling_set_status = pthread_setschedparam(pthread_self(),
     invalid ? -1 : scheduling_policy, &scheduling_parameters);
 scheduling_set_errno = errno;
 return (!invalid || scheduling_set_status != 0) && scheduling_unchanged();
}

/* Preserve native privilege/error behavior and independently re-query actual state. */
static inline bool scheduling_matches_set(int status, int observed_errno) {
 return status == scheduling_set_status && observed_errno == scheduling_set_errno &&
        scheduling_unchanged();
}
#endif
