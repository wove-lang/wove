/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_FDOPEN_ORACLE_H
#define WOVE_FDOPEN_ORACLE_H
#include <stdbool.h>
#include <stdio.h>

int fdopen_guard_descriptor(void);

/* Pure native observations may be shared by independent C/Wove units; mutable guard state has one separate owner. */
#if defined(WOVE_TEST_FDOPEN)
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

static const unsigned char fdopen_initial[] = {65, 0, 255, 42, 66, 67};

/* Create a real independent descriptor at offset two, without any persistent pathname. */
static inline int fdopen_new_descriptor(void) {
 FILE *seed = tmpfile();
 if (!seed) { return -1; }
 int descriptor = -1;
 /* The native descriptor carries a known nonempty binary file and a nonzero initial offset. */
 if (fwrite(fdopen_initial, 1, sizeof fdopen_initial, seed) == sizeof fdopen_initial &&
     fflush(seed) == 0 && fseek(seed, 2, SEEK_SET) == 0) {
  descriptor = dup(fileno(seed));
 }
 /* Failure releases any completed descriptor prefix before returning. */
 if (fclose(seed) != 0 && descriptor >= 0) {
  (void)close(descriptor);
  descriptor = -1;
 }
 return descriptor;
}

/* Query only an actual fixture-owned descriptor before another allocation can reuse its number. */
static inline bool fdopen_descriptor_open(int descriptor) {
 int saved = errno;
 bool present = descriptor >= 0 && fcntl(descriptor, F_GETFD) != -1;
 errno = saved;
 return present;
}

/* Adoption uses the exact input descriptor, rather than a duplicated replacement. */
static inline bool fdopen_same_descriptor(FILE *stream, int descriptor) {
 return fileno(stream) == descriptor;
}

/* Observe the complete file through a separately owned descriptor without changing stream position. */
static inline bool fdopen_contents(int descriptor, bool changed) {
 unsigned char bytes[sizeof fdopen_initial + 1];
 ssize_t count = pread(descriptor, bytes, sizeof bytes, 0);
 if (count != (ssize_t)sizeof fdopen_initial) { return false; }
 /* fdopen w+ retains the original length and tail, while the explicit Wove write changes only byte zero. */
 for (size_t index = 0; index < sizeof fdopen_initial; ++index) {
  unsigned char expected = changed && index == 0 ? 81 : fdopen_initial[index];
  if (bytes[index] != expected) { return false; }
 }
 return true;
}
#endif
#endif
