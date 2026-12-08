/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_SET_NAME_ORACLE_H
#define WOVE_SET_NAME_ORACLE_H
#include <errno.h>
#include <stdbool.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum { set_name_capacity = 256, set_name_long_length = 128 };
static char set_name_original[set_name_capacity];
static char set_name_expected[set_name_capacity];
static char set_name_long[set_name_long_length + 1];
static int set_name_status;
static int set_name_errno;
static bool set_name_active;
static bool set_name_no_entry;

/* Use each platform's actual native setter shape inside the C semantic oracle only. */
static inline int set_name_native(const char *text) {
 /* Darwin targets only the calling thread; Linux takes its live identity explicitly. */
#if defined(__APPLE__)
 return pthread_setname_np(text);
#else
 return pthread_setname_np(pthread_self(), text);
#endif
}

/* Verify text through the native getter without reading any failed output. */
static inline bool set_name_is(const char *expected) {
 char actual[set_name_capacity];
 return pthread_getname_np(pthread_self(), actual, sizeof actual) == 0 &&
        strcmp(actual, expected) == 0;
}

/* Restore and verify only this fixture's current-thread name on every active exit. */
static inline bool set_name_restore(void) {
 return set_name_is(set_name_original) ||
        (set_name_native(set_name_original) == 0 && set_name_is(set_name_original));
}

/* Make early restoration observable and fail if a rejected NUL input reached the setter. */
static void set_name_cleanup(void) {
 /* Normal completion explicitly disarms cleanup after checking restoration. */
 if (set_name_active) {
  bool unchanged = !set_name_no_entry || set_name_is(set_name_original);
  bool restored = set_name_restore();
  /* A failed cleanup or changed pre-entry state cannot be reported as a successful test. */
  if (!unchanged || !restored) {
   abort();
  }
  fputs("thread name restored\n", stderr);
 }
}

/* Capture any original name, including empty, before registering fixture-owned cleanup. */
static inline bool set_name_begin(void) {
 /* A failed native read provides no name bytes to save or restore. */
 if (pthread_getname_np(pthread_self(), set_name_original, sizeof set_name_original) != 0) {
  return false;
 }
 set_name_active = true;
 return atexit(set_name_cleanup) == 0;
}

/* Supply independent C text for each corresponding authored Wove input. */
static inline const char *set_name_text(int which) {
 /* The long fixture input is checked against the real native error result, not a shared limit constant. */
 if (which == 3) {
  memset(set_name_long, 'x', set_name_long_length);
  set_name_long[set_name_long_length] = '\0';
  return set_name_long;
 }
 return which == 0 ? "wove-case" : which == 1 ? "wove-\xce\xbb" : "";
}

/* Observe native status/errno and resulting text, then restore the same initial state for Wove. */
static inline bool set_name_prepare(int which) {
 /* The native reference and Wove request start from the same saved original state. */
 if (!set_name_restore()) {
  return false;
 }
 errno = EDOM;
 set_name_status = set_name_native(set_name_text(which));
 set_name_errno = errno;
 /* Capture actual post-call state without assuming whether a failure touched the name. */
 if (pthread_getname_np(pthread_self(), set_name_expected, sizeof set_name_expected) != 0) {
  return false;
 }
 return (which != 3 || set_name_status != 0) && set_name_restore();
}

/* Native state must still match after the caller reuses its shared source buffer. */
static inline bool set_name_matches(int status, int observed_errno) {
 return status == set_name_status && observed_errno == set_name_errno &&
        set_name_is(set_name_expected);
}

/* Require unchanged native state if the checked string adapter rejects before entry. */
static inline void set_name_guard_nul(void) {
 set_name_no_entry = true;
}

/* Verify explicit normal restoration and keep its ordinary stderr stream quiet. */
static inline bool set_name_finish(void) {
 bool restored = set_name_restore();
 /* Keep the fallback cleanup armed if explicit restoration failed. */
 if (restored) {
  set_name_active = false;
 }
 return restored;
}
#endif
