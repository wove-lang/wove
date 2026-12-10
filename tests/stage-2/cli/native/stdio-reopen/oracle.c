// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include "oracle.h"
#include <errno.h>
#include <stdint.h>
#if defined(_POSIX_C_SOURCE) || defined(_XOPEN_SOURCE) || defined(_GNU_SOURCE) || defined(_DARWIN_C_SOURCE)
#define FIXTURE_POSIX 1
#include <fcntl.h>
#include <unistd.h>
#else
#define FIXTURE_POSIX 0
#endif
#ifdef fclose
#undef fclose
#endif
static uintptr_t old_identity;
static int observed_closes;
static int expected_closes;
static int null_closes;
#if FIXTURE_POSIX
static int old_descriptor;
#endif
// Store an address observation, without retaining a usable borrowed FILE pointer.
void fixture_remember(FILE *stream) {
 old_identity = (uintptr_t)stream;
#if FIXTURE_POSIX
 old_descriptor = fileno(stream);
#endif
}
// Compare the actual successful result with its originating native identity.
bool fixture_same_identity(FILE *stream) { return (uintptr_t)stream == old_identity; }
// Supply the same incoming errno to the Wove and native operations.
void fixture_prepare_errno(void) { errno = EDOM; }
// Capture errno as the first operation after the raw replacement call.
int fixture_errno(void) { return errno; }
// Observe the stream flags only while the result is non-null and owned.
int fixture_state(FILE *stream) { return (feof(stream) ? 1 : 0) | (ferror(stream) ? 2 : 0); }
// Instrument generated Wove owner cleanup, leaving freopen itself entirely raw.
int fixture_fclose(FILE *stream) {
 // A null replacement result must not acquire destructor responsibility.
 if (stream == NULL) { ++null_closes; return EOF; }
 ++observed_closes; return fclose(stream);
}
// Compare with a separately compiled raw C call under the same native context.
bool fixture_matches(int kind, bool absent, int observed_errno, int initial_state, int byte) {
#if FIXTURE_POSIX
 // Check the missing-path failure before a reference allocation can reuse the descriptor.
 if (kind == 3 && absent) {
  int saved = errno;
  errno = 0;
  bool closed = old_descriptor >= 0 && fcntl(old_descriptor, F_GETFD) == -1 && errno == EBADF;
  errno = saved;
  // Preserve the actual failure without ever touching the invalid FILE pointer.
  if (!closed) { return false; }
 }
#endif
 const char *names[] = {"reopened.bin", NULL, "", "absent/target.bin"};
 const char *mode = kind == 3 ? "r" : "w+";
 FILE *original = tmpfile();
 // Allocation failure cannot establish a reference replacement outcome.
 if (original == NULL) { return false; }
 // Prove the initial EOF state before comparing how replacement clears it.
 if (fgetc(original) != EOF || !feof(original) || ferror(original)) { (void)fclose(original); return false; }
 errno = EDOM;
 FILE *result = freopen(names[kind], mode, original);
 int expected_errno = errno;
 // Neither the consumed original nor a null result may be accessed or closed.
 if (result == NULL) { return kind != 0 && absent && observed_errno == expected_errno && initial_state == -1 && byte == -1; }
 ++expected_closes;
 bool same = result == original;
 int expected_state = fixture_state(result);
 int written = fputc(42, result);
 int flushed = fflush(result);
 rewind(result);
 int expected_byte = fgetc(result);
 int closed = fclose(result);
 return kind != 3 && !absent && observed_errno == expected_errno && same && initial_state == expected_state &&
  written == 42 && flushed == 0 && byte == expected_byte && expected_byte == 42 && closed == 0;
}
// Every successful replacement result must drop once; failed results must never drop.
bool fixture_cleanup_matches(void) { return observed_closes == expected_closes && null_closes == 0; }
