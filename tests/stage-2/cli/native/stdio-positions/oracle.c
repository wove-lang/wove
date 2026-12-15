/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include "oracle.h"
#if defined(WOVE_TEST_POSITION)
#include <errno.h>
#include <stdlib.h>
#if defined(WOVE_POSITION_64)
typedef fpos64_t FixturePosition;
#else
typedef fpos_t FixturePosition;
#endif
static FixturePosition saved;
static bool captured;
static int expected_result, expected_errno;

/* Acquire a private canonical File with three small bytes and release every partial failure. */
FILE *position_stream(void) {
 FILE *stream = tmpfile();
 if (stream == NULL) return NULL;
 const unsigned char bytes[] = {65, 66, 67};
 if (fwrite(bytes, 1, sizeof bytes, stream) != sizeof bytes || fflush(stream) != 0) {
  fclose(stream);
  return NULL;
 }
 rewind(stream);
 return stream;
}

/* Read through the independent native stream without inspecting a position object. */
int position_reference_byte(FILE *stream) { return fgetc(stream); }

/* Preserve the native pushed-back input which a successful restore must discard. */
int position_reference_push(FILE *stream) { return ungetc(88, stream); }

/* Reach EOF after capture while keeping the saved native representation untouched. */
bool position_reference_tail(FILE *stream) {
 return fgetc(stream) == 66 && fgetc(stream) == 67 && fgetc(stream) == EOF && feof(stream) != 0;
}

/* Capture only through the actual native interface and remember whether the output is meaningful. */
void position_capture_reference(FILE *stream) {
 errno = EDOM;
#if defined(WOVE_POSITION_64)
 expected_result = fgetpos64(stream, &saved);
#else
 expected_result = fgetpos(stream, &saved);
#endif
 expected_errno = errno;
 captured = expected_result == 0;
}

/* Restore only a successful capture from this same reference stream; never read failed output. */
void position_restore_reference(FILE *stream) {
 if (!captured) abort();
 errno = EDOM;
#if defined(WOVE_POSITION_64)
 expected_result = fsetpos64(stream, &saved);
#else
 expected_result = fsetpos(stream, &saved);
#endif
 expected_errno = errno;
}

/* Compare raw native result/errno and stream indicators without comparing padding or opaque bytes. */
bool position_matches(FILE *actual, FILE *reference, int result, int observed_errno) {
 return result == expected_result && observed_errno == expected_errno &&
  (feof(actual) != 0) == (feof(reference) != 0) && (ferror(actual) != 0) == (ferror(reference) != 0);
}

#if defined(WOVE_POSITION_POSIX)
#include <fcntl.h>
#include <unistd.h>
static int descriptors[2];

/* Create a pipe-backed File from the outset; no saved position or backing replacement is involved. */
FILE *position_pipe(void) {
 int pipes[2];
 if (pipe(pipes) != 0) return NULL;
 unsigned char byte = 90;
 bool written = write(pipes[1], &byte, 1) == 1;
 bool closed = close(pipes[1]) == 0;
 if (!written || !closed) { close(pipes[0]); return NULL; }
 FILE *stream = fdopen(pipes[0], "r");
 if (stream == NULL) close(pipes[0]);
 return stream;
}

/* Keep native descriptor integers only; canonical File owners retain all close responsibility. */
void position_remember(FILE *actual, FILE *reference) {
 descriptors[0] = fileno(actual);
 descriptors[1] = fileno(reference);
}

/* Check both owners closed before another allocation can reuse their descriptor numbers. */
bool position_closed(void) {
 int saved_errno = errno;
 bool valid = descriptors[0] >= 0 && descriptors[1] >= 0;
 for (unsigned index = 0; index < 2; ++index) {
  errno = 0;
  if (fcntl(descriptors[index], F_GETFD) != -1 || errno != EBADF) valid = false;
 }
 errno = saved_errno;
 return valid;
}

/* A failed capture's native output is deliberately never read, copied or passed to restore. */
void position_failure_reference(FILE *stream) {
 FixturePosition ignored;
 errno = EDOM;
#if defined(WOVE_POSITION_64)
 expected_result = fgetpos64(stream, &ignored);
#else
 expected_result = fgetpos(stream, &ignored);
#endif
 expected_errno = errno;
}
#endif
#endif
