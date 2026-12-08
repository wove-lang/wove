/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_GETENTROPY_ORACLE_H
#define WOVE_GETENTROPY_ORACLE_H
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <sys/random.h>

enum { entropy_storage = 259, entropy_guard = 0xa5 };
static unsigned char entropy_expected[entropy_storage];
static int entropy_expected_status;
static int entropy_expected_errno;

/* Initialize the complete caller allocation, including its two outside guards. */
static inline void entropy_fill(unsigned char *buffer, size_t count) {
 memset(buffer, entropy_guard, count);
}

/* Capture only native status and errno; independent random outputs are never compared. */
static inline bool entropy_prepare(size_t count) {
 /* The over-limit 257-byte request still has a fully valid caller allocation. */
 if (count > entropy_storage - 2) {
  return false;
 }
 memset(entropy_expected, entropy_guard, sizeof entropy_expected);
 errno = EDOM;
 entropy_expected_status = getentropy(entropy_expected + 1, count);
 entropy_expected_errno = errno;
 return true;
}

/* Inspect only outside guards and native result semantics, never the output contents. */
static inline bool entropy_matches(const unsigned char *buffer, size_t storage,
                                  size_t count, int status, int observed_errno) {
 /* Keep real native failures distinct from compiler count rejection. */
 if (storage != sizeof entropy_expected || count > entropy_storage - 2 ||
     status != entropy_expected_status || observed_errno != entropy_expected_errno ||
     buffer[0] != entropy_guard || entropy_expected[0] != entropy_guard) {
  return false;
 }
 /* Ordinary and maximum requests succeed; 257 reaches the library's error path. */
 if ((count <= 256 && status != 0) || (count == 257 && status == 0)) {
  return false;
 }
 /* All bytes after the writable prefix remain outside both native calls. */
 for (size_t index = count + 1; index < storage; ++index) {
  /* Neither success nor failure may overwrite the suffix canary. */
  if (buffer[index] != entropy_guard || entropy_expected[index] != entropy_guard) {
   return false;
  }
 }
 return true;
}

/* Preserve the native size_t high bit in a pre-entry count-boundary control. */
static inline size_t entropy_high_count(void) {
 return SIZE_MAX / 2 + 1;
}
#endif
