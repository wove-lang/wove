// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_POSIX_FEATURE_ORACLE_H
#define WOVE_POSIX_FEATURE_ORACLE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <unistd.h>

#if defined(__APPLE__)
_Static_assert(_Generic((_POSIX2_CHAR_TERM), long:1, default:0), "native feature type: _POSIX2_CHAR_TERM");
_Static_assert(_Generic((_POSIX2_C_BIND), long:1, default:0), "native feature type: _POSIX2_C_BIND");
_Static_assert(_Generic((_POSIX2_C_DEV), long:1, default:0), "native feature type: _POSIX2_C_DEV");
_Static_assert(_Generic((_POSIX2_FORT_RUN), long:1, default:0), "native feature type: _POSIX2_FORT_RUN");
_Static_assert(_Generic((_POSIX2_LOCALEDEF), long:1, default:0), "native feature type: _POSIX2_LOCALEDEF");
_Static_assert(_Generic((_POSIX2_SW_DEV), long:1, default:0), "native feature type: _POSIX2_SW_DEV");
_Static_assert(_Generic((_POSIX2_UPE), long:1, default:0), "native feature type: _POSIX2_UPE");
_Static_assert(_Generic((_POSIX2_VERSION), long:1, default:0), "native feature type: _POSIX2_VERSION");
_Static_assert(_Generic((_POSIX_ADVISORY_INFO), int:1, default:0), "native feature type: _POSIX_ADVISORY_INFO");
_Static_assert(_Generic((_POSIX_ASYNCHRONOUS_IO), int:1, default:0), "native feature type: _POSIX_ASYNCHRONOUS_IO");
_Static_assert(_Generic((_POSIX_BARRIERS), int:1, default:0), "native feature type: _POSIX_BARRIERS");
_Static_assert(_Generic((_POSIX_CHOWN_RESTRICTED), long:1, default:0), "native feature type: _POSIX_CHOWN_RESTRICTED");
_Static_assert(_Generic((_POSIX_CLOCK_SELECTION), int:1, default:0), "native feature type: _POSIX_CLOCK_SELECTION");
_Static_assert(_Generic((_POSIX_CPUTIME), int:1, default:0), "native feature type: _POSIX_CPUTIME");
_Static_assert(_Generic((_POSIX_FSYNC), long:1, default:0), "native feature type: _POSIX_FSYNC");
_Static_assert(_Generic((_POSIX_IPV6), long:1, default:0), "native feature type: _POSIX_IPV6");
_Static_assert(_Generic((_POSIX_JOB_CONTROL), long:1, default:0), "native feature type: _POSIX_JOB_CONTROL");
_Static_assert(_Generic((_POSIX_MAPPED_FILES), long:1, default:0), "native feature type: _POSIX_MAPPED_FILES");
_Static_assert(_Generic((_POSIX_MEMLOCK), int:1, default:0), "native feature type: _POSIX_MEMLOCK");
_Static_assert(_Generic((_POSIX_MEMLOCK_RANGE), int:1, default:0), "native feature type: _POSIX_MEMLOCK_RANGE");
_Static_assert(_Generic((_POSIX_MEMORY_PROTECTION), long:1, default:0), "native feature type: _POSIX_MEMORY_PROTECTION");
_Static_assert(_Generic((_POSIX_MESSAGE_PASSING), int:1, default:0), "native feature type: _POSIX_MESSAGE_PASSING");
_Static_assert(_Generic((_POSIX_MONOTONIC_CLOCK), int:1, default:0), "native feature type: _POSIX_MONOTONIC_CLOCK");
_Static_assert(_Generic((_POSIX_NO_TRUNC), long:1, default:0), "native feature type: _POSIX_NO_TRUNC");
_Static_assert(_Generic((_POSIX_PRIORITIZED_IO), int:1, default:0), "native feature type: _POSIX_PRIORITIZED_IO");
_Static_assert(_Generic((_POSIX_PRIORITY_SCHEDULING), int:1, default:0), "native feature type: _POSIX_PRIORITY_SCHEDULING");
_Static_assert(_Generic((_POSIX_RAW_SOCKETS), int:1, default:0), "native feature type: _POSIX_RAW_SOCKETS");
_Static_assert(_Generic((_POSIX_READER_WRITER_LOCKS), long:1, default:0), "native feature type: _POSIX_READER_WRITER_LOCKS");
_Static_assert(_Generic((_POSIX_REALTIME_SIGNALS), int:1, default:0), "native feature type: _POSIX_REALTIME_SIGNALS");
_Static_assert(_Generic((_POSIX_REGEXP), long:1, default:0), "native feature type: _POSIX_REGEXP");
_Static_assert(_Generic((_POSIX_SAVED_IDS), long:1, default:0), "native feature type: _POSIX_SAVED_IDS");
_Static_assert(_Generic((_POSIX_SEMAPHORES), int:1, default:0), "native feature type: _POSIX_SEMAPHORES");
_Static_assert(_Generic((_POSIX_SHARED_MEMORY_OBJECTS), int:1, default:0), "native feature type: _POSIX_SHARED_MEMORY_OBJECTS");
_Static_assert(_Generic((_POSIX_SHELL), long:1, default:0), "native feature type: _POSIX_SHELL");
_Static_assert(_Generic((_POSIX_SPAWN), long:1, default:0), "native feature type: _POSIX_SPAWN");
_Static_assert(_Generic((_POSIX_SPIN_LOCKS), int:1, default:0), "native feature type: _POSIX_SPIN_LOCKS");
_Static_assert(_Generic((_POSIX_SPORADIC_SERVER), int:1, default:0), "native feature type: _POSIX_SPORADIC_SERVER");
_Static_assert(_Generic((_POSIX_SYNCHRONIZED_IO), int:1, default:0), "native feature type: _POSIX_SYNCHRONIZED_IO");
_Static_assert(_Generic((_POSIX_THREADS), long:1, default:0), "native feature type: _POSIX_THREADS");
_Static_assert(_Generic((_POSIX_THREAD_ATTR_STACKADDR), long:1, default:0), "native feature type: _POSIX_THREAD_ATTR_STACKADDR");
_Static_assert(_Generic((_POSIX_THREAD_ATTR_STACKSIZE), long:1, default:0), "native feature type: _POSIX_THREAD_ATTR_STACKSIZE");
_Static_assert(_Generic((_POSIX_THREAD_CPUTIME), int:1, default:0), "native feature type: _POSIX_THREAD_CPUTIME");
_Static_assert(_Generic((_POSIX_THREAD_PRIORITY_SCHEDULING), int:1, default:0), "native feature type: _POSIX_THREAD_PRIORITY_SCHEDULING");
_Static_assert(_Generic((_POSIX_THREAD_PRIO_INHERIT), int:1, default:0), "native feature type: _POSIX_THREAD_PRIO_INHERIT");
_Static_assert(_Generic((_POSIX_THREAD_PRIO_PROTECT), int:1, default:0), "native feature type: _POSIX_THREAD_PRIO_PROTECT");
_Static_assert(_Generic((_POSIX_THREAD_PROCESS_SHARED), long:1, default:0), "native feature type: _POSIX_THREAD_PROCESS_SHARED");
_Static_assert(_Generic((_POSIX_THREAD_SAFE_FUNCTIONS), long:1, default:0), "native feature type: _POSIX_THREAD_SAFE_FUNCTIONS");
_Static_assert(_Generic((_POSIX_THREAD_SPORADIC_SERVER), int:1, default:0), "native feature type: _POSIX_THREAD_SPORADIC_SERVER");
_Static_assert(_Generic((_POSIX_TIMEOUTS), int:1, default:0), "native feature type: _POSIX_TIMEOUTS");
_Static_assert(_Generic((_POSIX_TIMERS), int:1, default:0), "native feature type: _POSIX_TIMERS");
_Static_assert(_Generic((_POSIX_TYPED_MEMORY_OBJECTS), int:1, default:0), "native feature type: _POSIX_TYPED_MEMORY_OBJECTS");
_Static_assert(_Generic((_POSIX_V7_ILP32_OFF32), int:1, default:0), "native feature type: _POSIX_V7_ILP32_OFF32");
_Static_assert(_Generic((_POSIX_V7_ILP32_OFFBIG), int:1, default:0), "native feature type: _POSIX_V7_ILP32_OFFBIG");
_Static_assert(_Generic((_POSIX_V7_LP64_OFF64), int:1, default:0), "native feature type: _POSIX_V7_LP64_OFF64");
_Static_assert(_Generic((_POSIX_V7_LPBIG_OFFBIG), int:1, default:0), "native feature type: _POSIX_V7_LPBIG_OFFBIG");
_Static_assert(_Generic((_POSIX_VDISABLE), unsigned char:1, default:0), "native feature type: _POSIX_VDISABLE");
_Static_assert(_Generic((_POSIX_VERSION), long:1, default:0), "native feature type: _POSIX_VERSION");
_Static_assert(_Generic((_XOPEN_CRYPT), int:1, default:0), "native feature type: _XOPEN_CRYPT");
_Static_assert(_Generic((_XOPEN_ENH_I18N), int:1, default:0), "native feature type: _XOPEN_ENH_I18N");
_Static_assert(_Generic((_XOPEN_REALTIME), int:1, default:0), "native feature type: _XOPEN_REALTIME");
_Static_assert(_Generic((_XOPEN_REALTIME_THREADS), int:1, default:0), "native feature type: _XOPEN_REALTIME_THREADS");
_Static_assert(_Generic((_XOPEN_SHM), int:1, default:0), "native feature type: _XOPEN_SHM");
_Static_assert(_Generic((_XOPEN_UNIX), int:1, default:0), "native feature type: _XOPEN_UNIX");
_Static_assert(_Generic((_XOPEN_VERSION), int:1, default:0), "native feature type: _XOPEN_VERSION");
static const int32_t expected_i32[] = {
    _POSIX_ADVISORY_INFO,
    _POSIX_ASYNCHRONOUS_IO,
    _POSIX_BARRIERS,
    _POSIX_CLOCK_SELECTION,
    _POSIX_CPUTIME,
    _POSIX_MEMLOCK,
    _POSIX_MEMLOCK_RANGE,
    _POSIX_MESSAGE_PASSING,
    _POSIX_MONOTONIC_CLOCK,
    _POSIX_PRIORITIZED_IO,
    _POSIX_PRIORITY_SCHEDULING,
    _POSIX_RAW_SOCKETS,
    _POSIX_REALTIME_SIGNALS,
    _POSIX_SEMAPHORES,
    _POSIX_SHARED_MEMORY_OBJECTS,
    _POSIX_SPIN_LOCKS,
    _POSIX_SPORADIC_SERVER,
    _POSIX_SYNCHRONIZED_IO,
    _POSIX_THREAD_CPUTIME,
    _POSIX_THREAD_PRIORITY_SCHEDULING,
    _POSIX_THREAD_PRIO_INHERIT,
    _POSIX_THREAD_PRIO_PROTECT,
    _POSIX_THREAD_SPORADIC_SERVER,
    _POSIX_TIMEOUTS,
    _POSIX_TIMERS,
    _POSIX_TYPED_MEMORY_OBJECTS,
    _POSIX_V7_ILP32_OFF32,
    _POSIX_V7_ILP32_OFFBIG,
    _POSIX_V7_LP64_OFF64,
    _POSIX_V7_LPBIG_OFFBIG,
    _XOPEN_CRYPT,
    _XOPEN_ENH_I18N,
    _XOPEN_REALTIME,
    _XOPEN_REALTIME_THREADS,
    _XOPEN_SHM,
    _XOPEN_UNIX,
    _XOPEN_VERSION,
};
static const long expected_long[] = {
    _POSIX2_CHAR_TERM,
    _POSIX2_C_BIND,
    _POSIX2_C_DEV,
    _POSIX2_FORT_RUN,
    _POSIX2_LOCALEDEF,
    _POSIX2_SW_DEV,
    _POSIX2_UPE,
    _POSIX2_VERSION,
    _POSIX_CHOWN_RESTRICTED,
    _POSIX_FSYNC,
    _POSIX_IPV6,
    _POSIX_JOB_CONTROL,
    _POSIX_MAPPED_FILES,
    _POSIX_MEMORY_PROTECTION,
    _POSIX_NO_TRUNC,
    _POSIX_READER_WRITER_LOCKS,
    _POSIX_REGEXP,
    _POSIX_SAVED_IDS,
    _POSIX_SHELL,
    _POSIX_SPAWN,
    _POSIX_THREADS,
    _POSIX_THREAD_ATTR_STACKADDR,
    _POSIX_THREAD_ATTR_STACKSIZE,
    _POSIX_THREAD_PROCESS_SHARED,
    _POSIX_THREAD_SAFE_FUNCTIONS,
    _POSIX_VERSION,
};
static const uint8_t expected_byte[] = {
    _POSIX_VDISABLE,
};
#elif defined(__linux__) && defined(__aarch64__)
_Static_assert(_Generic((_POSIX2_CHAR_TERM), long:1, default:0), "native feature type: _POSIX2_CHAR_TERM");
_Static_assert(_Generic((_POSIX2_C_BIND), long:1, default:0), "native feature type: _POSIX2_C_BIND");
_Static_assert(_Generic((_POSIX2_C_DEV), long:1, default:0), "native feature type: _POSIX2_C_DEV");
_Static_assert(_Generic((_POSIX2_LOCALEDEF), long:1, default:0), "native feature type: _POSIX2_LOCALEDEF");
_Static_assert(_Generic((_POSIX2_SW_DEV), long:1, default:0), "native feature type: _POSIX2_SW_DEV");
_Static_assert(_Generic((_POSIX2_VERSION), long:1, default:0), "native feature type: _POSIX2_VERSION");
_Static_assert(_Generic((_POSIX_ADVISORY_INFO), long:1, default:0), "native feature type: _POSIX_ADVISORY_INFO");
_Static_assert(_Generic((_POSIX_ASYNCHRONOUS_IO), long:1, default:0), "native feature type: _POSIX_ASYNCHRONOUS_IO");
_Static_assert(_Generic((_POSIX_ASYNC_IO), int:1, default:0), "native feature type: _POSIX_ASYNC_IO");
_Static_assert(_Generic((_POSIX_BARRIERS), long:1, default:0), "native feature type: _POSIX_BARRIERS");
_Static_assert(_Generic((_POSIX_CHOWN_RESTRICTED), int:1, default:0), "native feature type: _POSIX_CHOWN_RESTRICTED");
_Static_assert(_Generic((_POSIX_CLOCK_SELECTION), long:1, default:0), "native feature type: _POSIX_CLOCK_SELECTION");
_Static_assert(_Generic((_POSIX_CPUTIME), int:1, default:0), "native feature type: _POSIX_CPUTIME");
_Static_assert(_Generic((_POSIX_FSYNC), long:1, default:0), "native feature type: _POSIX_FSYNC");
_Static_assert(_Generic((_POSIX_IPV6), long:1, default:0), "native feature type: _POSIX_IPV6");
_Static_assert(_Generic((_POSIX_JOB_CONTROL), int:1, default:0), "native feature type: _POSIX_JOB_CONTROL");
_Static_assert(_Generic((_POSIX_MAPPED_FILES), long:1, default:0), "native feature type: _POSIX_MAPPED_FILES");
_Static_assert(_Generic((_POSIX_MEMLOCK), long:1, default:0), "native feature type: _POSIX_MEMLOCK");
_Static_assert(_Generic((_POSIX_MEMLOCK_RANGE), long:1, default:0), "native feature type: _POSIX_MEMLOCK_RANGE");
_Static_assert(_Generic((_POSIX_MEMORY_PROTECTION), long:1, default:0), "native feature type: _POSIX_MEMORY_PROTECTION");
_Static_assert(_Generic((_POSIX_MESSAGE_PASSING), long:1, default:0), "native feature type: _POSIX_MESSAGE_PASSING");
_Static_assert(_Generic((_POSIX_MONOTONIC_CLOCK), int:1, default:0), "native feature type: _POSIX_MONOTONIC_CLOCK");
_Static_assert(_Generic((_POSIX_NO_TRUNC), int:1, default:0), "native feature type: _POSIX_NO_TRUNC");
_Static_assert(_Generic((_POSIX_PRIORITIZED_IO), long:1, default:0), "native feature type: _POSIX_PRIORITIZED_IO");
_Static_assert(_Generic((_POSIX_PRIORITY_SCHEDULING), long:1, default:0), "native feature type: _POSIX_PRIORITY_SCHEDULING");
_Static_assert(_Generic((_POSIX_RAW_SOCKETS), long:1, default:0), "native feature type: _POSIX_RAW_SOCKETS");
_Static_assert(_Generic((_POSIX_READER_WRITER_LOCKS), long:1, default:0), "native feature type: _POSIX_READER_WRITER_LOCKS");
_Static_assert(_Generic((_POSIX_REALTIME_SIGNALS), long:1, default:0), "native feature type: _POSIX_REALTIME_SIGNALS");
_Static_assert(_Generic((_POSIX_REGEXP), int:1, default:0), "native feature type: _POSIX_REGEXP");
_Static_assert(_Generic((_POSIX_SAVED_IDS), int:1, default:0), "native feature type: _POSIX_SAVED_IDS");
_Static_assert(_Generic((_POSIX_SEMAPHORES), long:1, default:0), "native feature type: _POSIX_SEMAPHORES");
_Static_assert(_Generic((_POSIX_SHARED_MEMORY_OBJECTS), long:1, default:0), "native feature type: _POSIX_SHARED_MEMORY_OBJECTS");
_Static_assert(_Generic((_POSIX_SHELL), int:1, default:0), "native feature type: _POSIX_SHELL");
_Static_assert(_Generic((_POSIX_SPAWN), long:1, default:0), "native feature type: _POSIX_SPAWN");
_Static_assert(_Generic((_POSIX_SPIN_LOCKS), long:1, default:0), "native feature type: _POSIX_SPIN_LOCKS");
_Static_assert(_Generic((_POSIX_SPORADIC_SERVER), int:1, default:0), "native feature type: _POSIX_SPORADIC_SERVER");
_Static_assert(_Generic((_POSIX_SYNCHRONIZED_IO), long:1, default:0), "native feature type: _POSIX_SYNCHRONIZED_IO");
_Static_assert(_Generic((_POSIX_THREADS), long:1, default:0), "native feature type: _POSIX_THREADS");
_Static_assert(_Generic((_POSIX_THREAD_ATTR_STACKADDR), long:1, default:0), "native feature type: _POSIX_THREAD_ATTR_STACKADDR");
_Static_assert(_Generic((_POSIX_THREAD_ATTR_STACKSIZE), long:1, default:0), "native feature type: _POSIX_THREAD_ATTR_STACKSIZE");
_Static_assert(_Generic((_POSIX_THREAD_CPUTIME), int:1, default:0), "native feature type: _POSIX_THREAD_CPUTIME");
_Static_assert(_Generic((_POSIX_THREAD_PRIORITY_SCHEDULING), long:1, default:0), "native feature type: _POSIX_THREAD_PRIORITY_SCHEDULING");
_Static_assert(_Generic((_POSIX_THREAD_PRIO_INHERIT), long:1, default:0), "native feature type: _POSIX_THREAD_PRIO_INHERIT");
_Static_assert(_Generic((_POSIX_THREAD_PRIO_PROTECT), long:1, default:0), "native feature type: _POSIX_THREAD_PRIO_PROTECT");
_Static_assert(_Generic((_POSIX_THREAD_PROCESS_SHARED), long:1, default:0), "native feature type: _POSIX_THREAD_PROCESS_SHARED");
_Static_assert(_Generic((_POSIX_THREAD_ROBUST_PRIO_INHERIT), long:1, default:0), "native feature type: _POSIX_THREAD_ROBUST_PRIO_INHERIT");
_Static_assert(_Generic((_POSIX_THREAD_ROBUST_PRIO_PROTECT), int:1, default:0), "native feature type: _POSIX_THREAD_ROBUST_PRIO_PROTECT");
_Static_assert(_Generic((_POSIX_THREAD_SAFE_FUNCTIONS), long:1, default:0), "native feature type: _POSIX_THREAD_SAFE_FUNCTIONS");
_Static_assert(_Generic((_POSIX_THREAD_SPORADIC_SERVER), int:1, default:0), "native feature type: _POSIX_THREAD_SPORADIC_SERVER");
_Static_assert(_Generic((_POSIX_TIMEOUTS), long:1, default:0), "native feature type: _POSIX_TIMEOUTS");
_Static_assert(_Generic((_POSIX_TIMERS), long:1, default:0), "native feature type: _POSIX_TIMERS");
_Static_assert(_Generic((_POSIX_TYPED_MEMORY_OBJECTS), int:1, default:0), "native feature type: _POSIX_TYPED_MEMORY_OBJECTS");
_Static_assert(_Generic((_POSIX_V7_ILP32_OFF32), int:1, default:0), "native feature type: _POSIX_V7_ILP32_OFF32");
_Static_assert(_Generic((_POSIX_V7_ILP32_OFFBIG), int:1, default:0), "native feature type: _POSIX_V7_ILP32_OFFBIG");
_Static_assert(_Generic((_POSIX_V7_LP64_OFF64), int:1, default:0), "native feature type: _POSIX_V7_LP64_OFF64");
_Static_assert(_Generic((_POSIX_V7_LPBIG_OFFBIG), int:1, default:0), "native feature type: _POSIX_V7_LPBIG_OFFBIG");
_Static_assert(_Generic((_POSIX_VDISABLE), int:1, default:0), "native feature type: _POSIX_VDISABLE");
_Static_assert(_Generic((_POSIX_VERSION), long:1, default:0), "native feature type: _POSIX_VERSION");
_Static_assert(_Generic((_XOPEN_ENH_I18N), int:1, default:0), "native feature type: _XOPEN_ENH_I18N");
_Static_assert(_Generic((_XOPEN_REALTIME), int:1, default:0), "native feature type: _XOPEN_REALTIME");
_Static_assert(_Generic((_XOPEN_REALTIME_THREADS), int:1, default:0), "native feature type: _XOPEN_REALTIME_THREADS");
_Static_assert(_Generic((_XOPEN_SHM), int:1, default:0), "native feature type: _XOPEN_SHM");
_Static_assert(_Generic((_XOPEN_UNIX), int:1, default:0), "native feature type: _XOPEN_UNIX");
_Static_assert(_Generic((_XOPEN_VERSION), int:1, default:0), "native feature type: _XOPEN_VERSION");
static const int32_t expected_i32[] = {
    _POSIX_ASYNC_IO,
    _POSIX_CHOWN_RESTRICTED,
    _POSIX_CPUTIME,
    _POSIX_JOB_CONTROL,
    _POSIX_MONOTONIC_CLOCK,
    _POSIX_NO_TRUNC,
    _POSIX_REGEXP,
    _POSIX_SAVED_IDS,
    _POSIX_SHELL,
    _POSIX_SPORADIC_SERVER,
    _POSIX_THREAD_CPUTIME,
    _POSIX_THREAD_ROBUST_PRIO_PROTECT,
    _POSIX_THREAD_SPORADIC_SERVER,
    _POSIX_TYPED_MEMORY_OBJECTS,
    _POSIX_V7_ILP32_OFF32,
    _POSIX_V7_ILP32_OFFBIG,
    _POSIX_V7_LP64_OFF64,
    _POSIX_V7_LPBIG_OFFBIG,
    _POSIX_VDISABLE,
    _XOPEN_ENH_I18N,
    _XOPEN_REALTIME,
    _XOPEN_REALTIME_THREADS,
    _XOPEN_SHM,
    _XOPEN_UNIX,
    _XOPEN_VERSION,
};
static const long expected_long[] = {
    _POSIX2_CHAR_TERM,
    _POSIX2_C_BIND,
    _POSIX2_C_DEV,
    _POSIX2_LOCALEDEF,
    _POSIX2_SW_DEV,
    _POSIX2_VERSION,
    _POSIX_ADVISORY_INFO,
    _POSIX_ASYNCHRONOUS_IO,
    _POSIX_BARRIERS,
    _POSIX_CLOCK_SELECTION,
    _POSIX_FSYNC,
    _POSIX_IPV6,
    _POSIX_MAPPED_FILES,
    _POSIX_MEMLOCK,
    _POSIX_MEMLOCK_RANGE,
    _POSIX_MEMORY_PROTECTION,
    _POSIX_MESSAGE_PASSING,
    _POSIX_PRIORITIZED_IO,
    _POSIX_PRIORITY_SCHEDULING,
    _POSIX_RAW_SOCKETS,
    _POSIX_READER_WRITER_LOCKS,
    _POSIX_REALTIME_SIGNALS,
    _POSIX_SEMAPHORES,
    _POSIX_SHARED_MEMORY_OBJECTS,
    _POSIX_SPAWN,
    _POSIX_SPIN_LOCKS,
    _POSIX_SYNCHRONIZED_IO,
    _POSIX_THREADS,
    _POSIX_THREAD_ATTR_STACKADDR,
    _POSIX_THREAD_ATTR_STACKSIZE,
    _POSIX_THREAD_PRIORITY_SCHEDULING,
    _POSIX_THREAD_PRIO_INHERIT,
    _POSIX_THREAD_PRIO_PROTECT,
    _POSIX_THREAD_PROCESS_SHARED,
    _POSIX_THREAD_ROBUST_PRIO_INHERIT,
    _POSIX_THREAD_SAFE_FUNCTIONS,
    _POSIX_TIMEOUTS,
    _POSIX_TIMERS,
    _POSIX_VERSION,
};
#elif defined(__linux__) && defined(__x86_64__)
_Static_assert(_Generic((_POSIX2_CHAR_TERM), long:1, default:0), "native feature type: _POSIX2_CHAR_TERM");
_Static_assert(_Generic((_POSIX2_C_BIND), long:1, default:0), "native feature type: _POSIX2_C_BIND");
_Static_assert(_Generic((_POSIX2_C_DEV), long:1, default:0), "native feature type: _POSIX2_C_DEV");
_Static_assert(_Generic((_POSIX2_LOCALEDEF), long:1, default:0), "native feature type: _POSIX2_LOCALEDEF");
_Static_assert(_Generic((_POSIX2_SW_DEV), long:1, default:0), "native feature type: _POSIX2_SW_DEV");
_Static_assert(_Generic((_POSIX2_VERSION), long:1, default:0), "native feature type: _POSIX2_VERSION");
_Static_assert(_Generic((_POSIX_ADVISORY_INFO), long:1, default:0), "native feature type: _POSIX_ADVISORY_INFO");
_Static_assert(_Generic((_POSIX_ASYNCHRONOUS_IO), long:1, default:0), "native feature type: _POSIX_ASYNCHRONOUS_IO");
_Static_assert(_Generic((_POSIX_ASYNC_IO), int:1, default:0), "native feature type: _POSIX_ASYNC_IO");
_Static_assert(_Generic((_POSIX_BARRIERS), long:1, default:0), "native feature type: _POSIX_BARRIERS");
_Static_assert(_Generic((_POSIX_CHOWN_RESTRICTED), int:1, default:0), "native feature type: _POSIX_CHOWN_RESTRICTED");
_Static_assert(_Generic((_POSIX_CLOCK_SELECTION), long:1, default:0), "native feature type: _POSIX_CLOCK_SELECTION");
_Static_assert(_Generic((_POSIX_CPUTIME), int:1, default:0), "native feature type: _POSIX_CPUTIME");
_Static_assert(_Generic((_POSIX_FSYNC), long:1, default:0), "native feature type: _POSIX_FSYNC");
_Static_assert(_Generic((_POSIX_IPV6), long:1, default:0), "native feature type: _POSIX_IPV6");
_Static_assert(_Generic((_POSIX_JOB_CONTROL), int:1, default:0), "native feature type: _POSIX_JOB_CONTROL");
_Static_assert(_Generic((_POSIX_MAPPED_FILES), long:1, default:0), "native feature type: _POSIX_MAPPED_FILES");
_Static_assert(_Generic((_POSIX_MEMLOCK), long:1, default:0), "native feature type: _POSIX_MEMLOCK");
_Static_assert(_Generic((_POSIX_MEMLOCK_RANGE), long:1, default:0), "native feature type: _POSIX_MEMLOCK_RANGE");
_Static_assert(_Generic((_POSIX_MEMORY_PROTECTION), long:1, default:0), "native feature type: _POSIX_MEMORY_PROTECTION");
_Static_assert(_Generic((_POSIX_MESSAGE_PASSING), long:1, default:0), "native feature type: _POSIX_MESSAGE_PASSING");
_Static_assert(_Generic((_POSIX_MONOTONIC_CLOCK), int:1, default:0), "native feature type: _POSIX_MONOTONIC_CLOCK");
_Static_assert(_Generic((_POSIX_NO_TRUNC), int:1, default:0), "native feature type: _POSIX_NO_TRUNC");
_Static_assert(_Generic((_POSIX_PRIORITIZED_IO), long:1, default:0), "native feature type: _POSIX_PRIORITIZED_IO");
_Static_assert(_Generic((_POSIX_PRIORITY_SCHEDULING), long:1, default:0), "native feature type: _POSIX_PRIORITY_SCHEDULING");
_Static_assert(_Generic((_POSIX_RAW_SOCKETS), long:1, default:0), "native feature type: _POSIX_RAW_SOCKETS");
_Static_assert(_Generic((_POSIX_READER_WRITER_LOCKS), long:1, default:0), "native feature type: _POSIX_READER_WRITER_LOCKS");
_Static_assert(_Generic((_POSIX_REALTIME_SIGNALS), long:1, default:0), "native feature type: _POSIX_REALTIME_SIGNALS");
_Static_assert(_Generic((_POSIX_REGEXP), int:1, default:0), "native feature type: _POSIX_REGEXP");
_Static_assert(_Generic((_POSIX_SAVED_IDS), int:1, default:0), "native feature type: _POSIX_SAVED_IDS");
_Static_assert(_Generic((_POSIX_SEMAPHORES), long:1, default:0), "native feature type: _POSIX_SEMAPHORES");
_Static_assert(_Generic((_POSIX_SHARED_MEMORY_OBJECTS), long:1, default:0), "native feature type: _POSIX_SHARED_MEMORY_OBJECTS");
_Static_assert(_Generic((_POSIX_SHELL), int:1, default:0), "native feature type: _POSIX_SHELL");
_Static_assert(_Generic((_POSIX_SPAWN), long:1, default:0), "native feature type: _POSIX_SPAWN");
_Static_assert(_Generic((_POSIX_SPIN_LOCKS), long:1, default:0), "native feature type: _POSIX_SPIN_LOCKS");
_Static_assert(_Generic((_POSIX_SPORADIC_SERVER), int:1, default:0), "native feature type: _POSIX_SPORADIC_SERVER");
_Static_assert(_Generic((_POSIX_SYNCHRONIZED_IO), long:1, default:0), "native feature type: _POSIX_SYNCHRONIZED_IO");
_Static_assert(_Generic((_POSIX_THREADS), long:1, default:0), "native feature type: _POSIX_THREADS");
_Static_assert(_Generic((_POSIX_THREAD_ATTR_STACKADDR), long:1, default:0), "native feature type: _POSIX_THREAD_ATTR_STACKADDR");
_Static_assert(_Generic((_POSIX_THREAD_ATTR_STACKSIZE), long:1, default:0), "native feature type: _POSIX_THREAD_ATTR_STACKSIZE");
_Static_assert(_Generic((_POSIX_THREAD_CPUTIME), int:1, default:0), "native feature type: _POSIX_THREAD_CPUTIME");
_Static_assert(_Generic((_POSIX_THREAD_PRIORITY_SCHEDULING), long:1, default:0), "native feature type: _POSIX_THREAD_PRIORITY_SCHEDULING");
_Static_assert(_Generic((_POSIX_THREAD_PRIO_INHERIT), long:1, default:0), "native feature type: _POSIX_THREAD_PRIO_INHERIT");
_Static_assert(_Generic((_POSIX_THREAD_PRIO_PROTECT), long:1, default:0), "native feature type: _POSIX_THREAD_PRIO_PROTECT");
_Static_assert(_Generic((_POSIX_THREAD_PROCESS_SHARED), long:1, default:0), "native feature type: _POSIX_THREAD_PROCESS_SHARED");
_Static_assert(_Generic((_POSIX_THREAD_ROBUST_PRIO_INHERIT), long:1, default:0), "native feature type: _POSIX_THREAD_ROBUST_PRIO_INHERIT");
_Static_assert(_Generic((_POSIX_THREAD_ROBUST_PRIO_PROTECT), int:1, default:0), "native feature type: _POSIX_THREAD_ROBUST_PRIO_PROTECT");
_Static_assert(_Generic((_POSIX_THREAD_SAFE_FUNCTIONS), long:1, default:0), "native feature type: _POSIX_THREAD_SAFE_FUNCTIONS");
_Static_assert(_Generic((_POSIX_THREAD_SPORADIC_SERVER), int:1, default:0), "native feature type: _POSIX_THREAD_SPORADIC_SERVER");
_Static_assert(_Generic((_POSIX_TIMEOUTS), long:1, default:0), "native feature type: _POSIX_TIMEOUTS");
_Static_assert(_Generic((_POSIX_TIMERS), long:1, default:0), "native feature type: _POSIX_TIMERS");
_Static_assert(_Generic((_POSIX_TYPED_MEMORY_OBJECTS), int:1, default:0), "native feature type: _POSIX_TYPED_MEMORY_OBJECTS");
_Static_assert(_Generic((_POSIX_V7_LP64_OFF64), int:1, default:0), "native feature type: _POSIX_V7_LP64_OFF64");
_Static_assert(_Generic((_POSIX_V7_LPBIG_OFFBIG), int:1, default:0), "native feature type: _POSIX_V7_LPBIG_OFFBIG");
_Static_assert(_Generic((_POSIX_VDISABLE), int:1, default:0), "native feature type: _POSIX_VDISABLE");
_Static_assert(_Generic((_POSIX_VERSION), long:1, default:0), "native feature type: _POSIX_VERSION");
_Static_assert(_Generic((_XOPEN_ENH_I18N), int:1, default:0), "native feature type: _XOPEN_ENH_I18N");
_Static_assert(_Generic((_XOPEN_REALTIME), int:1, default:0), "native feature type: _XOPEN_REALTIME");
_Static_assert(_Generic((_XOPEN_REALTIME_THREADS), int:1, default:0), "native feature type: _XOPEN_REALTIME_THREADS");
_Static_assert(_Generic((_XOPEN_SHM), int:1, default:0), "native feature type: _XOPEN_SHM");
_Static_assert(_Generic((_XOPEN_UNIX), int:1, default:0), "native feature type: _XOPEN_UNIX");
_Static_assert(_Generic((_XOPEN_VERSION), int:1, default:0), "native feature type: _XOPEN_VERSION");
static const int32_t expected_i32[] = {
    _POSIX_ASYNC_IO,
    _POSIX_CHOWN_RESTRICTED,
    _POSIX_CPUTIME,
    _POSIX_JOB_CONTROL,
    _POSIX_MONOTONIC_CLOCK,
    _POSIX_NO_TRUNC,
    _POSIX_REGEXP,
    _POSIX_SAVED_IDS,
    _POSIX_SHELL,
    _POSIX_SPORADIC_SERVER,
    _POSIX_THREAD_CPUTIME,
    _POSIX_THREAD_ROBUST_PRIO_PROTECT,
    _POSIX_THREAD_SPORADIC_SERVER,
    _POSIX_TYPED_MEMORY_OBJECTS,
    _POSIX_V7_LP64_OFF64,
    _POSIX_V7_LPBIG_OFFBIG,
    _POSIX_VDISABLE,
    _XOPEN_ENH_I18N,
    _XOPEN_REALTIME,
    _XOPEN_REALTIME_THREADS,
    _XOPEN_SHM,
    _XOPEN_UNIX,
    _XOPEN_VERSION,
};
static const long expected_long[] = {
    _POSIX2_CHAR_TERM,
    _POSIX2_C_BIND,
    _POSIX2_C_DEV,
    _POSIX2_LOCALEDEF,
    _POSIX2_SW_DEV,
    _POSIX2_VERSION,
    _POSIX_ADVISORY_INFO,
    _POSIX_ASYNCHRONOUS_IO,
    _POSIX_BARRIERS,
    _POSIX_CLOCK_SELECTION,
    _POSIX_FSYNC,
    _POSIX_IPV6,
    _POSIX_MAPPED_FILES,
    _POSIX_MEMLOCK,
    _POSIX_MEMLOCK_RANGE,
    _POSIX_MEMORY_PROTECTION,
    _POSIX_MESSAGE_PASSING,
    _POSIX_PRIORITIZED_IO,
    _POSIX_PRIORITY_SCHEDULING,
    _POSIX_RAW_SOCKETS,
    _POSIX_READER_WRITER_LOCKS,
    _POSIX_REALTIME_SIGNALS,
    _POSIX_SEMAPHORES,
    _POSIX_SHARED_MEMORY_OBJECTS,
    _POSIX_SPAWN,
    _POSIX_SPIN_LOCKS,
    _POSIX_SYNCHRONIZED_IO,
    _POSIX_THREADS,
    _POSIX_THREAD_ATTR_STACKADDR,
    _POSIX_THREAD_ATTR_STACKSIZE,
    _POSIX_THREAD_PRIORITY_SCHEDULING,
    _POSIX_THREAD_PRIO_INHERIT,
    _POSIX_THREAD_PRIO_PROTECT,
    _POSIX_THREAD_PROCESS_SHARED,
    _POSIX_THREAD_ROBUST_PRIO_INHERIT,
    _POSIX_THREAD_SAFE_FUNCTIONS,
    _POSIX_TIMEOUTS,
    _POSIX_TIMERS,
    _POSIX_VERSION,
};
#else
#error "Feature fixture requires an inventoried Darwin or glibc target"
#endif

/* Compare each int expression without changing its native value or parameter type. */
static inline bool fixture_i32(const int32_t *actual, uint32_t count) {
    size_t expected_count = sizeof(expected_i32) / sizeof(expected_i32[0]);
    /* The complete available native type group must be represented exactly once. */
    if (count != expected_count) { return false; }
    /* The bridge lends the supplied element count without retaining the view. */
    for (uint32_t index = 0; index < count; ++index) {
        /* A mismatched native feature value retains the test failure. */
        if (actual[index] != expected_i32[index]) { return false; }
    }
    return true;
}

/* Compare each long expression without changing its native value or parameter type. */
static inline bool fixture_long(const long *actual, uint32_t count) {
    size_t expected_count = sizeof(expected_long) / sizeof(expected_long[0]);
    /* The complete available native type group must be represented exactly once. */
    if (count != expected_count) { return false; }
    /* The bridge lends the supplied element count without retaining the view. */
    for (uint32_t index = 0; index < count; ++index) {
        /* A mismatched native feature value retains the test failure. */
        if (actual[index] != expected_long[index]) { return false; }
    }
    return true;
}

#if defined(__APPLE__)
/* Compare each unsigned char expression without changing its native value or parameter type. */
static inline bool fixture_byte(const uint8_t *actual, uint32_t count) {
    size_t expected_count = sizeof(expected_byte) / sizeof(expected_byte[0]);
    /* The complete available native type group must be represented exactly once. */
    if (count != expected_count) { return false; }
    /* The bridge lends the supplied element count without retaining the view. */
    for (uint32_t index = 0; index < count; ++index) {
        /* A mismatched native feature value retains the test failure. */
        if (actual[index] != expected_byte[index]) { return false; }
    }
    return true;
}
#endif

#endif
