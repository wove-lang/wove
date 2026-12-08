/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_PRIORITY_ORACLE_H
#define WOVE_PRIORITY_ORACLE_H
#include <errno.h>
#include <stdbool.h>
#include <pthread.h>
#include <sched.h>
static int priority_policy;
static struct sched_param priority_parameters;
static int priority_status;
static int priority_errno;
/* Capture the existing live current-thread policy and priority. */
static inline bool priority_begin(void) {
 return pthread_getschedparam(pthread_self(), &priority_policy, &priority_parameters) == 0;
}
/* Return the captured native integer without deriving a range or another valid priority. */
static inline int priority_current(void) {
 return priority_parameters.sched_priority;
}
/* Observe state through the native getter without changing policy or priority. */
static inline bool priority_unchanged(void) {
 int policy;
 struct sched_param parameters;
 return pthread_getschedparam(pthread_self(), &policy, &parameters) == 0 &&
        policy == priority_policy && parameters.sched_priority == priority_parameters.sched_priority;
}
/* Reapply only the original priority, or ask the native API to reject an invalid one. */
static inline bool priority_prepare(bool invalid) {
 errno = EDOM;
 priority_status = pthread_setschedprio(pthread_self(), invalid ? -1 : priority_current());
 priority_errno = errno;
 return (!invalid || priority_status != 0) && priority_unchanged();
}
/* Compare native error-number/errno behavior and verify unchanged policy and state. */
static inline bool priority_matches(int status, int observed_errno) {
 return status == priority_status && observed_errno == priority_errno && priority_unchanged();
}
#endif
