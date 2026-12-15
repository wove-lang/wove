// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_HOST_NAMES_ORACLE_H
#define WOVE_HOST_NAMES_ORACLE_H
#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/param.h>
#include <unistd.h>

static char name_expected[MAXHOSTNAMELEN + 1];
static size_t name_requested, name_defined;
static int name_status, name_saved_errno;

// Derive a full buffer from the native host/domain bound, with a separate guard byte in Wove.
static inline uint32_t name_capacity(void) {
 return (uint32_t)sizeof(name_expected);
}

// Initialize every caller-owned byte so guard checks never read indeterminate storage.
static inline void name_fill(char *buffer, size_t count) {
 memset(buffer, 0x5a, count);
}

// Execute only the selected real native call, preserving its status, errno and defined output extent.
static inline void name_prepare(uint32_t capacity) {
 name_requested = capacity;
 name_defined = 0;
 memset(name_expected, 0x5a, sizeof(name_expected));
 errno = EDOM;
#if defined(WOVE_TEST_DOMAIN)
 name_status = getdomainname(name_expected, capacity);
#else
 name_status = gethostname(name_expected, capacity);
#endif
 name_saved_errno = errno;
 if (name_status == 0) {
  const char *end = memchr(name_expected, 0, capacity);
  name_defined = end ? (size_t)(end - name_expected) + 1 : capacity;
 }
#if defined(__linux__) && !defined(WOVE_TEST_DOMAIN)
 // Current glibc documents the truncated hostname prefix even when returning ENAMETOOLONG.
 if (name_status == -1 && name_saved_errno == ENAMETOOLONG) {
  name_defined = capacity;
 }
#endif
 errno = EDOM;
}

// Snapshot errno immediately after the Wove bridge call.
static inline int name_errno(void) {
 return errno;
}

// Compare native results and defined bytes only; all storage beyond the supplied capacity stays guarded.
static inline bool name_matches(const char *buffer, size_t count, int actual, int actual_errno) {
 if (actual != name_status || actual_errno != name_saved_errno || count <= name_requested) return false;
 if (memcmp(buffer, name_expected, name_defined) != 0) return false;
 for (size_t i = name_requested; i < count; ++i) {
  if ((unsigned char)buffer[i] != 0x5a) return false;
 }
 return true;
}
#endif
