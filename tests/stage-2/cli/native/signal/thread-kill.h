/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_THREAD_KILL_ORACLE_H
#define WOVE_THREAD_KILL_ORACLE_H
#include <errno.h>
#include <pthread.h>
#include <signal.h>
#include <stdbool.h>

/* Compare only the live current identity and signal zero, which sends no signal. */
static inline bool thread_kill_matches(pthread_t thread, int actual, int actual_errno) {
 /* The fixture never creates, expires or probes a foreign thread identifier. */
 if (!pthread_equal(thread, pthread_self())) {
  return false;
 }
 errno = EDOM;
 int expected = pthread_kill(pthread_self(), 0);
 return actual == expected && actual_errno == errno;
}
#endif
