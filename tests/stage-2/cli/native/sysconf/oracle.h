// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_SYSCONF_ORACLE_H
#define WOVE_SYSCONF_ORACLE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <errno.h>
#include <unistd.h>

static long (*volatile query_reference)(int) = sysconf;
static const int common_selectors[] = {
    _SC_CLK_TCK,
    _SC_2_CHAR_TERM,
    _SC_2_C_BIND,
    _SC_2_C_DEV,
    _SC_2_FORT_RUN,
    _SC_2_LOCALEDEF,
    _SC_2_SW_DEV,
    _SC_2_UPE,
    _SC_2_VERSION,
    _SC_ADVISORY_INFO,
    _SC_AIO_LISTIO_MAX,
    _SC_AIO_MAX,
    _SC_AIO_PRIO_DELTA_MAX,
    _SC_ASYNCHRONOUS_IO,
    _SC_ATEXIT_MAX,
    _SC_BARRIERS,
    _SC_BC_BASE_MAX,
    _SC_BC_DIM_MAX,
    _SC_BC_SCALE_MAX,
    _SC_BC_STRING_MAX,
    _SC_CLOCK_SELECTION,
    _SC_COLL_WEIGHTS_MAX,
    _SC_CPUTIME,
    _SC_DELAYTIMER_MAX,
    _SC_EXPR_NEST_MAX,
    _SC_FSYNC,
    _SC_GETGR_R_SIZE_MAX,
    _SC_GETPW_R_SIZE_MAX,
    _SC_HOST_NAME_MAX,
    _SC_IOV_MAX,
    _SC_IPV6,
    _SC_JOB_CONTROL,
    _SC_LINE_MAX,
    _SC_LOGIN_NAME_MAX,
    _SC_MAPPED_FILES,
    _SC_MEMLOCK,
    _SC_MEMLOCK_RANGE,
    _SC_MEMORY_PROTECTION,
    _SC_MESSAGE_PASSING,
    _SC_MONOTONIC_CLOCK,
    _SC_MQ_OPEN_MAX,
    _SC_MQ_PRIO_MAX,
    _SC_NPROCESSORS_CONF,
    _SC_PAGE_SIZE,
    _SC_PHYS_PAGES,
    _SC_PRIORITIZED_IO,
    _SC_PRIORITY_SCHEDULING,
    _SC_RAW_SOCKETS,
    _SC_READER_WRITER_LOCKS,
    _SC_REALTIME_SIGNALS,
    _SC_REGEXP,
    _SC_RE_DUP_MAX,
    _SC_RTSIG_MAX,
    _SC_SAVED_IDS,
    _SC_SEMAPHORES,
    _SC_SEM_NSEMS_MAX,
    _SC_SEM_VALUE_MAX,
    _SC_SHARED_MEMORY_OBJECTS,
    _SC_SHELL,
    _SC_SIGQUEUE_MAX,
    _SC_SPAWN,
    _SC_SPIN_LOCKS,
    _SC_SPORADIC_SERVER,
    _SC_SS_REPL_MAX,
    _SC_STREAM_MAX,
    _SC_SYMLOOP_MAX,
    _SC_SYNCHRONIZED_IO,
    _SC_THREADS,
    _SC_THREAD_ATTR_STACKADDR,
    _SC_THREAD_ATTR_STACKSIZE,
    _SC_THREAD_CPUTIME,
    _SC_THREAD_DESTRUCTOR_ITERATIONS,
    _SC_THREAD_KEYS_MAX,
    _SC_THREAD_PRIORITY_SCHEDULING,
    _SC_THREAD_PRIO_INHERIT,
    _SC_THREAD_PRIO_PROTECT,
    _SC_THREAD_PROCESS_SHARED,
    _SC_THREAD_SAFE_FUNCTIONS,
    _SC_THREAD_SPORADIC_SERVER,
    _SC_THREAD_STACK_MIN,
    _SC_THREAD_THREADS_MAX,
    _SC_TIMEOUTS,
    _SC_TIMERS,
    _SC_TIMER_MAX,
    _SC_TTY_NAME_MAX,
    _SC_TYPED_MEMORY_OBJECTS,
    _SC_TZNAME_MAX,
    _SC_XOPEN_CRYPT,
    _SC_XOPEN_ENH_I18N,
    _SC_XOPEN_REALTIME,
    _SC_XOPEN_REALTIME_THREADS,
    _SC_XOPEN_SHM,
    _SC_XOPEN_UNIX,
    _SC_XOPEN_VERSION,
};
#if defined(__linux__)
static const int platform_selectors[] = {
    _SC_THREAD_ROBUST_PRIO_INHERIT,
    _SC_THREAD_ROBUST_PRIO_PROTECT,
    _SC_V7_ILP32_OFF32,
    _SC_V7_ILP32_OFFBIG,
    _SC_V7_LP64_OFF64,
    _SC_V7_LPBIG_OFFBIG,
};
#endif

/* Compare the complete authored selector batch with independent native expressions. */
static inline bool fixture_values(const int32_t *actual, uint32_t count, bool platform_specific) {
    const int *expected = common_selectors;
    size_t length = sizeof(common_selectors) / sizeof(common_selectors[0]);
    /* Linux exposes the robust-thread and V7 ABI selector declarations absent on Darwin. */
    if (platform_specific) {
#if defined(__linux__)
        expected = platform_selectors;
        length = sizeof(platform_selectors) / sizeof(platform_selectors[0]);
#else
        return false;
#endif
    }
    /* Every Wove selector must have its corresponding native expression in this exact batch. */
    if (count != length) { return false; }
    /* The bridge proves the input view covers the supplied element count. */
    for (uint32_t index = 0; index < count; ++index) {
        /* A mismatched selector retains the fixture's failure result. */
        if (actual[index] != expected[index]) { return false; }
    }
    return true;
}

/* Compare stable process limits and options; topology-dependent selectors are value-checked only. */
static inline bool fixture_stable(int32_t selector) {
    return selector != _SC_NPROCESSORS_CONF && selector != _SC_PHYS_PAGES;
}

/* A zero initial errno distinguishes indeterminate limits from native failures. */
static inline void fixture_prepare(void) { errno = 0; }

/* Preserve the entire C long result and saved errno, including -1 and invalid selectors. */
static inline bool fixture_result(int32_t selector, long actual, int32_t saved_errno) {
    errno = 0;
    long expected = query_reference(selector);
    int error = errno;
    return actual == expected && saved_errno == error;
}
#endif
