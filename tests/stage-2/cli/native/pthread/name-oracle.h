/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_PTHREAD_NAME_ORACLE_H
#define WOVE_PTHREAD_NAME_ORACLE_H
#include <errno.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { name_fixture_capacity = 128, name_guard = 0x5a };
static unsigned char name_expected[name_fixture_capacity + 2];
static int name_expected_status;
static int name_expected_errno;
static char name_original[name_fixture_capacity];
static bool name_changed;

/* Set only this fixture's current thread, using the native platform's public call. */
static inline int name_set_current(const char *text) {
 /* Select only the native setup spelling; no Wove setter is exposed. */
#if defined(__APPLE__)
 return pthread_setname_np(text);
#else
 return pthread_setname_np(pthread_self(), text);
#endif
}

/* Restore and verify the exact original name, including an initially empty name. */
static inline bool name_complete(void) {
 /* A failed native restoration remains owned by the exit cleanup. */
 if (name_changed) {
  /* Do not discard the restoration obligation on failure. */
  if (name_set_current(name_original) != 0) {
   return false;
  }
  name_changed = false;
 }
 char actual[name_fixture_capacity];
 return pthread_getname_np(pthread_self(), actual, sizeof actual) == 0 &&
        memchr(actual, 0, sizeof actual) != NULL && strcmp(actual, name_original) == 0;
}

/* Make cleanup observable on normal, early and failed Wove returns. */
static void name_restore(void) {
 bool pending = name_changed;
 /* An un-restored name makes the fixture fail even after an early successful return. */
 if (!name_complete()) {
  fputs("thread name restoration failed\n", stderr);
  abort();
 }
 /* The normal path already verified restoration; the early path needs an observable receipt. */
 if (pending) {
  fputs("thread name restored\n", stderr);
 }
}

/* Establish owned test state without assuming the program's original name. */
static inline bool name_begin(void) {
 /* Capture before registering cleanup or changing any native thread state. */
 if (pthread_getname_np(pthread_self(), name_original, sizeof name_original) != 0 ||
     memchr(name_original, 0, sizeof name_original) == NULL || atexit(name_restore) != 0) {
  return false;
 }
 /* A short fixture-owned name fits the two supported native public interfaces. */
 if (name_set_current("wove-live-name") != 0) {
  return false;
 }
 name_changed = true;
 return true;
}

/* Choose fixture storage, rather than assuming a native thread-name limit. */
static inline unsigned int name_capacity(void) {
 return name_fixture_capacity;
}

/* Observe the smallest positive capacity accepted for this actual live name. */
static inline unsigned int name_required(void) {
 char scratch[name_fixture_capacity];
 /* Each candidate tests native behavior; no platform name-length constant is inferred. */
 for (size_t count = 1; count <= sizeof scratch; ++count) {
  memset(scratch, name_guard, sizeof scratch);
  /* A successful native getter must terminate within its supplied storage. */
  if (pthread_getname_np(pthread_self(), scratch, count) == 0) {
   return memchr(scratch, 0, count) != NULL ? (unsigned int)count : 0;
  }
 }
 return 0;
}

/* Fill the caller's complete guarded allocation through an ordinary output loan. */
static inline void name_fill(char *buffer, size_t count) {
 memset(buffer, name_guard, count);
}

/* Capture status, errno and text from the same native operation and live identity. */
static inline bool name_prepare(size_t capacity) {
 /* Keep the native control inside this fixture's complete allocation. */
 if (capacity > name_fixture_capacity) {
  return false;
 }
 memset(name_expected, name_guard, sizeof name_expected);
 errno = EDOM;
 name_expected_status = pthread_getname_np(pthread_self(), (char *)name_expected + 1, capacity);
 name_expected_errno = errno;
 return true;
}

/* Check both outside guards and only the specified successful text bytes. */
static inline bool name_matches(const char *buffer, size_t storage, size_t capacity,
                               int status, int observed_errno) {
 /* Status and errno remain native, including undersized-buffer failures. */
 if (storage != sizeof name_expected || capacity > name_fixture_capacity ||
     status != name_expected_status || observed_errno != name_expected_errno ||
     (unsigned char)buffer[0] != name_guard || name_expected[0] != name_guard) {
  fprintf(stderr, "name status/errno/guard: capacity=%zu actual=%d/%d native=%d/%d prefix=%u/%u\n",
          capacity, status, observed_errno, name_expected_status, name_expected_errno,
          (unsigned char)buffer[0], name_expected[0]);
  return false;
 }
 /* The suffix includes all storage beyond the actual writable view. */
 for (size_t index = capacity + 1; index < storage; ++index) {
  /* Neither native call may modify the bytes outside its requested prefix. */
  if ((unsigned char)buffer[index] != name_guard || name_expected[index] != name_guard) {
   fprintf(stderr, "name suffix guard: capacity=%zu index=%zu actual=%u native=%u\n",
           capacity, index, (unsigned char)buffer[index], name_expected[index]);
   return false;
  }
 }
 /* Error-buffer contents are not required to be specified or equal. */
 if (status != 0 || capacity == 0) {
  return true;
 }
 const char *end = memchr(buffer + 1, 0, capacity);
 const unsigned char *expected_end = memchr(name_expected + 1, 0, capacity);
 /* Both successful calls must contain their terminator within capacity. */
 if (end == NULL || expected_end == NULL) {
  fprintf(stderr, "name terminator missing at capacity=%zu\n", capacity);
  return false;
 }
 size_t length = (size_t)(expected_end - (name_expected + 1)) + 1;
 return (size_t)(end - (buffer + 1)) + 1 == length &&
        memcmp(buffer + 1, name_expected + 1, length) == 0;
}

/* Require a real write after the native borrow has ended. */
static inline bool name_reused(char value) {
 return value == 'Q';
}

/* Exercise the original size_t high bit without assuming its target width. */
static inline size_t name_high_count(void) {
 return SIZE_MAX / 2 + 1;
}
#endif
