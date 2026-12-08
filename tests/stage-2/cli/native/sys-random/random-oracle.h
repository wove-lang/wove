/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_GETRANDOM_ORACLE_H
#define WOVE_GETRANDOM_ORACLE_H
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <sys/random.h>
#include <unistd.h>

#ifdef __linux__
enum { random_storage = 515, random_guard = 0xa5 };
static unsigned char random_reference[random_storage];
static ssize_t random_reference_result;
static int random_reference_errno;
static volatile unsigned char random_observed;

/* Initialize known caller storage without assigning any expected random output. */
static inline void random_fill(unsigned char *buffer, size_t count) {
 memset(buffer, random_guard, count);
}

/* Check an independent call's admissible result without requiring a complete read. */
static inline bool random_result_valid(ssize_t result, int error, size_t count) {
 /* Negative results expose the documented native nonblocking/interruption failures. */
 if (result == -1) {
  return error == EAGAIN || error == EINTR || error == ENOSYS;
 }
 return result >= 0 && (size_t)result <= count && (count == 0 || result > 0);
}

/* Observe only returned bytes; no value, statistic or equality constrains entropy. */
static inline void random_observe(const unsigned char *buffer, ssize_t result) {
 /* Failed calls expose no readable output prefix. */
 if (result < 0) {
  return;
 }
 /* The native successful count is the only bound for reading random bytes. */
 for (size_t index = 0; index < (size_t)result; ++index) {
  random_observed = buffer[index];
 }
}

/* Capture a real nonblocking native call and its immediate errno independently. */
static inline bool random_prepare(size_t count, unsigned int flags, bool invalid) {
 /* Every request, including an invalid-flag request, owns its complete valid view. */
 if (count > random_storage - 2 || !(flags & GRND_NONBLOCK)) {
  return false;
 }
 memset(random_reference, random_guard, sizeof random_reference);
 errno = EDOM;
 random_reference_result = getrandom(random_reference + 1, count, flags);
 random_reference_errno = errno;
 /* Invalid flags have a deterministic native status and errno. */
 if (invalid) {
  return random_reference_result == -1 && random_reference_errno == EINVAL;
 }
 return random_result_valid(random_reference_result, random_reference_errno, count);
}

/* Retain outside guards and result semantics without comparing independent random calls. */
static inline bool random_matches(const unsigned char *buffer, size_t storage,
                                  size_t count, ssize_t result, int error,
                                  bool invalid) {
 /* Check only known guard bytes and the original signed native result shape. */
 if (storage != sizeof random_reference || count > storage - 2 ||
     buffer[0] != random_guard || random_reference[0] != random_guard) {
  return false;
 }
 /* Compare native results only for the deterministic invalid-flag failure. */
 if (invalid) {
  /* Neither failure's requested interior is inspected. */
  if (result != random_reference_result || error != random_reference_errno) {
   return false;
  }
 } else {
  /* Separate ordinary calls may legitimately differ in counts and error outcomes. */
  if (!random_result_valid(result, error, count)) {
   return false;
  }
  random_observe(buffer + 1, result);
  random_observe(random_reference + 1, random_reference_result);
 }
 /* The entire suffix lies outside each requested view, even on partial/error results. */
 for (size_t index = count + 1; index < storage; ++index) {
  /* Preserve both independent caller allocations' outside sentinels. */
  if (buffer[index] != random_guard || random_reference[index] != random_guard) {
   return false;
  }
 }
 return true;
}

/* Compare imported flag values with their actual C definitions without hardcoded bits. */
static inline bool random_flags_match(unsigned int nonblock, unsigned int random) {
 return nonblock == GRND_NONBLOCK && random == GRND_RANDOM;
}

/* Derive an invalid flag mask at the native unsigned-int width, without guessed bits. */
static inline unsigned int random_invalid_flags(void) {
 return ~0U;
}

/* Retain the native size_t high bit for descriptor rejection before entry. */
static inline size_t random_high_count(void) {
 return SIZE_MAX / 2 + 1;
}

#ifdef GRND_INSECURE
/* Verify the optional flag value without requesting insecure output or assuming kernel support. */
static inline bool random_insecure_matches(unsigned int flags) {
 return flags == GRND_INSECURE;
}
#endif
#endif
#endif
