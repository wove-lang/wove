/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include "oracle.h"
#if defined(WOVE_TEST_LARGE_FILE)
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <sys/stat.h>
#include <unistd.h>
static bool root_owned;
static int descriptors[2] = {-1, -1};
static uintptr_t old_identity;
static int expected_result, expected_errno, constructor_errno;
static LargeOffset expected_position;

/* Acquire only a newly created private fixture directory in the staged build tree. */
bool large_setup(void) {
 if (mkdir("large-file-fixture", 0700) != 0) return false;
 root_owned = true;
 return true;
}

/* Remove only names beneath the directory this fixture successfully created. */
bool large_cleanup(void) {
 if (!root_owned) return false;
 const char *names[] = {"large-file-fixture/actual.bin", "large-file-fixture/reference.bin",
  "large-file-fixture/reopened-actual.bin", "large-file-fixture/reopened-reference.bin"};
 bool valid = true;
 /* The native tests can create exactly these four regular-file names. */
 for (unsigned index = 0; index < sizeof names / sizeof names[0]; ++index) {
  if (unlink(names[index]) != 0 && errno != ENOENT) valid = false;
 }
 if (rmdir("large-file-fixture") != 0) valid = false;
 root_owned = false;
 return valid;
}

/* Record native integers only, leaving both File close responsibilities with Wove. */
void large_remember(FILE *actual, FILE *reference) {
 descriptors[0] = fileno(actual);
 descriptors[1] = fileno(reference);
}

/* Keep only an identity observation and descriptor before the original File is consumed. */
void large_original(FILE *actual) {
 old_identity = (uintptr_t)actual;
 descriptors[0] = fileno(actual);
 descriptors[1] = -1;
}

/* Observe owner cleanup before another allocation can reuse a remembered descriptor. */
bool large_dropped(void) {
 int saved = errno;
 bool valid = descriptors[0] >= 0;
 /* An absent second slot represents no acquired native descriptor. */
 for (unsigned index = 0; index < 2; ++index) {
  if (descriptors[index] < 0) continue;
  errno = 0;
  if (fcntl(descriptors[index], F_GETFD) != -1 || errno != EBADF) valid = false;
 }
 errno = saved;
 return valid;
}

/* Select only the actual native constructor named by this fixture variant. */
static FILE *native_tmp(void) {
#if defined(WOVE_LARGE_64)
 return tmpfile64();
#else
 return tmpfile();
#endif


}

/* Preserve the native offset type all the way through the reference seek. */
static int native_seek(FILE *stream, LargeOffset offset, int origin) {
#if defined(WOVE_LARGE_64)
 return fseeko64(stream, offset, origin);
#else
 return fseeko(stream, offset, origin);
#endif
}

/* Keep a native offset result without converting it to a guessed builtin width. */
static LargeOffset native_tell(FILE *stream) {
#if defined(WOVE_LARGE_64)
 return ftello64(stream);
#else
 return ftello(stream);
#endif
}

/* Transfer a real independent native temporary stream into the same canonical File owner. */
FILE *large_reference_tmp(void) {
 errno = EDOM;
 FILE *result = native_tmp();
 constructor_errno = errno;
 return result;
}

/* Compare the original native open on a different private filename under identical mode semantics. */
FILE *large_reference_open(void) {
 errno = EDOM;
#if defined(WOVE_LARGE_64)
 FILE *result = fopen64("large-file-fixture/reference.bin", "w+");
#else
 FILE *result = fopen("large-file-fixture/reference.bin", "w+");
#endif
 constructor_errno = errno;
 return result;
}

/* Create a private nonseekable stream and release every partial descriptor acquisition. */
FILE *large_pipe(void) {
 int pipes[2];
 if (pipe(pipes) != 0) return NULL;
 unsigned char byte = 90;
 bool written = write(pipes[1], &byte, 1) == 1;
 bool closed = close(pipes[1]) == 0;
 /* No File owner exists before fdopen succeeds. */
 if (!written || !closed) { close(pipes[0]); return NULL; }
 FILE *result = fdopen(pipes[0], "r");
 if (result == NULL) close(pipes[0]);
 return result;
}

/* The target is beyond 32 bits; seeking here never writes or allocates a large data file. */
LargeOffset large_wide(void) { return (LargeOffset)UINT64_C(0x100000011); }

/* Forward the actual native signed failure input and reset position with the same type. */
LargeOffset large_negative(void) { return (LargeOffset)-1; }

/* Preserve a native zero offset without substituting a caller-visible builtin type. */
LargeOffset large_zero(void) { return (LargeOffset)0; }

/* Record each raw native seek outcome before any observation can change errno. */
void large_prepare_seek(FILE *reference, LargeOffset offset, int origin) {
 errno = EDOM;
 expected_result = native_seek(reference, offset, origin);
 expected_errno = errno;
}

/* Retain native status, errno and indicators on both successful and failing streams. */
bool large_seek_matches(FILE *actual, FILE *reference, int result, int observed_errno) {
 return result == expected_result && observed_errno == expected_errno &&
  (feof(actual) != 0) == (feof(reference) != 0) && (ferror(actual) != 0) == (ferror(reference) != 0);
}

/* Capture the complete native position or signed failure sentinel. */
void large_prepare_tell(FILE *reference) {
 errno = EDOM;
 expected_position = native_tell(reference);
 expected_errno = errno;
}

/* Scalar position results carry every native bit and no stream loan. */
bool large_tell_matches(FILE *actual, FILE *reference, LargeOffset result, int observed_errno) {
 return result == expected_position && observed_errno == expected_errno &&
  (feof(actual) != 0) == (feof(reference) != 0) && (ferror(actual) != 0) == (ferror(reference) != 0);
}

/* Prove the beyond-32-bit seek did not write a large or sparse data file. */
bool large_empty(FILE *actual, FILE *reference) {
 struct stat first, second;
 return fstat(fileno(actual), &first) == 0 && fstat(fileno(reference), &second) == 0 &&
  first.st_size == 0 && second.st_size == 0 && (uintmax_t)native_tell(actual) > UINT32_MAX && native_tell(actual) == large_wide() && native_tell(reference) == large_wide();
}

/* Read the still-unconsumed private pipe byte after failed seek/tell operations. */
int large_reference_byte(FILE *reference) { return fgetc(reference); }

/* Both constructors must preserve their incoming errno and create distinct live owned streams. */
bool large_constructor_matches(FILE *actual, FILE *reference, int observed_errno) {
 return actual != reference && observed_errno == constructor_errno &&
  fcntl(fileno(actual), F_GETFD) != -1 && fcntl(fileno(reference), F_GETFD) != -1;
}

/* Compare actual native byte I/O and independently read back the two small files. */
bool large_byte_matches(FILE *actual, FILE *reference, int result, int observed_errno) {
 errno = EDOM;
 int expected = fputc(42, reference);
 int saved = errno;
 if (result != expected || result != 42 || observed_errno != saved) return false;
 if (fflush(actual) != 0 || fflush(reference) != 0) return false;
 rewind(actual);
 rewind(reference);
 return fgetc(actual) == 42 && fgetc(reference) == 42 && fgetc(actual) == EOF && fgetc(reference) == EOF;
}

/* A real private missing-directory open must return null without acquiring cleanup responsibility. */
bool large_missing_open(int observed_errno) {
 errno = EDOM;
#if defined(WOVE_LARGE_64)
 FILE *result = fopen64("large-file-fixture/absent/reference.bin", "r");
#else
 FILE *result = fopen("large-file-fixture/absent/reference.bin", "r");
#endif
 int expected = errno;
 if (result != NULL) { fclose(result); return false; }
 return observed_errno == expected && expected == ENOENT;
}

/* Observe EOF/error state only through a currently valid live File. */
int large_state(FILE *stream) { return (feof(stream) ? 1 : 0) | (ferror(stream) ? 2 : 0); }

/* Compare replacement before a reference allocation can reuse an invalidated descriptor. */
static bool reopen_matches(FILE *actual, int observed_errno, int state, int byte, const char *path, const char *mode) {
 if (actual == NULL) {
  int saved = errno;
  errno = 0;
  bool closed = fcntl(descriptors[0], F_GETFD) == -1 && errno == EBADF;
  errno = saved;
  if (!closed) return false;
 } else {
  if ((uintptr_t)actual != old_identity) return false;
  descriptors[0] = fileno(actual);
 }
 FILE *original = native_tmp();
 if (original == NULL) return false;
 if (fgetc(original) != EOF || !feof(original)) { fclose(original); return false; }
 uintptr_t identity = (uintptr_t)original;
 int original_fd = fileno(original);
 errno = EDOM;
#if defined(WOVE_LARGE_64)
 FILE *result = freopen64(path, mode, original);
#else
 FILE *result = freopen(path, mode, original);
#endif
 int expected = errno;
 /* Null invalidates the original stream, which must never be dereferenced or closed again. */
 if (result == NULL) {
  errno = 0;
  bool closed = fcntl(original_fd, F_GETFD) == -1 && errno == EBADF;
  return actual == NULL && observed_errno == expected && state == -1 && byte == -1 && closed;
 }
 int initial_state = large_state(result);
 bool same = (uintptr_t)result == identity;
 bool written = fputc(42, result) == 42 && fflush(result) == 0;
 rewind(result);
 int expected_byte = fgetc(result);
 bool closed = fclose(result) == 0;
 return actual != NULL && observed_errno == expected && state == initial_state &&
  same && written && byte == expected_byte && byte == 42 && closed;
}

/* Keep the successful explicit replacement pathname and mode as real native operands. */
bool large_reopen_named(FILE *actual, int observed_errno, int state, int byte) {
 return reopen_matches(actual, observed_errno, state, byte, "large-file-fixture/reopened-reference.bin", "w+");
}

/* Preserve native null-filename mode change without inventing a companion API. */
bool large_reopen_null(FILE *actual, int observed_errno, int state, int byte) {
 return reopen_matches(actual, observed_errno, state, byte, NULL, "w+");
}

/* Failed replacement must retire the original owner while preserving native failure facts. */
bool large_reopen_missing(FILE *actual, int observed_errno, int state, int byte) {
 return reopen_matches(actual, observed_errno, state, byte, "large-file-fixture/absent/reference.bin", "r");
}
#endif

#if defined(WOVE_TEST_ISO_OPEN)
#include <errno.h>

/* Compare ordinary strict-ISO temporary-stream I/O without any POSIX descriptor or positioning API. */
bool large_iso_bytes(FILE *actual, int result, int observed_errno) {
 FILE *reference = tmpfile();
 if (reference == NULL) return false;
 errno = EDOM;
 int expected = fputc(42, reference);
 int saved = errno;
 bool valid = actual != reference && result == expected && result == 42 && observed_errno == saved;
 valid = fflush(actual) == 0 && fflush(reference) == 0 && valid;
 rewind(actual);
 rewind(reference);
 valid = fgetc(actual) == 42 && fgetc(reference) == 42 && valid;
 valid = fgetc(actual) == EOF && fgetc(reference) == EOF && valid;
 return fclose(reference) == 0 && valid;
}

/* Compare a private missing-path open and close only an unexpectedly acquired reference stream. */
bool large_iso_missing(int observed_errno) {
 errno = EDOM;
 FILE *reference = fopen("iso-absent/reference.bin", "r");
 int expected = errno;
 if (reference != NULL) { fclose(reference); return false; }
 return observed_errno == expected;
}
#endif
