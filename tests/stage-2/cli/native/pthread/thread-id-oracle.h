/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_THREAD_ID_ORACLE_H
#define WOVE_THREAD_ID_ORACLE_H
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <pthread.h>
static uint64_t thread_id_expected;
static int thread_id_status;
static int thread_id_errno;
/* Capture only the current live thread's ID, with native result and errno. */
static inline void thread_id_prepare(void) {
 errno = EDOM;
 thread_id_status = pthread_threadid_np(pthread_self(), &thread_id_expected);
 thread_id_errno = errno;
}
/* Read an output ID only on success; impose no numeric or post-exit identity claim. */
static inline bool thread_id_matches(const uint64_t *value, int status, int observed_errno) {
 return status == thread_id_status && observed_errno == thread_id_errno &&
        (status != 0 || *value == thread_id_expected);
}
#endif
