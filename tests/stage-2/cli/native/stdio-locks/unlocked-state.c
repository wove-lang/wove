/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include "unlocked-state.h"
#if defined(WOVE_TEST_STREAM_STATE)
#include "oracle.h"
static int query_descriptors[2] = {-1, -1};

/* Create a private read-only stream; close only the pre-stream descriptor and unlink its path. */
FILE *query_open(void) {
 char path[] = "wove-stream-query-XXXXXX";
 int descriptor = mkstemp(path);
 if (descriptor < 0) return NULL;
 const unsigned char byte = 'Q';
 int wrote = write(descriptor, &byte, 1) == 1;
 int closed = close(descriptor);
 /* The descriptor has not been adopted by a FILE; setup failure still removes the owned path. */
 if (!wrote || closed != 0) {
  unlink(path);
  return NULL;
 }
 FILE *stream = fopen(path, "r");
 /* A failed path cleanup releases the newly created owner instead of leaking a stream. */
 if (unlink(path) != 0) {
  if (stream != NULL) fclose(stream);
  return NULL;
 }
 return stream;
}

/* Remember integers only; the two Wove File owners retain all close responsibility. */
void query_remember(FILE *stream, FILE *reference) {
 query_descriptors[0] = fileno(stream);
 query_descriptors[1] = fileno(reference);
}

/* Compare raw native queries, original descriptor identity and the independent stream's state/position. */
bool query_state(FILE *stream, FILE *reference, int descriptor, int end, int failure) {
 return descriptor == fileno_unlocked(stream) && descriptor == fileno(stream) &&
  descriptor == query_descriptors[0] && fcntl(descriptor, F_GETFD) >= 0 &&
  end == feof_unlocked(stream) && failure == ferror_unlocked(stream) &&
  end == feof_unlocked(reference) && failure == ferror_unlocked(reference) &&
  ftell(stream) == ftell(reference);
}

/* Advance the independent read-only stream through the same actual native input operation. */
bool query_read_reference(FILE *reference, int actual) { return actual == fgetc(reference); }

/* Observe a legitimate read-only-stream output failure without invalidating either underlying descriptor. */
bool query_write_reference(FILE *reference, int character, int actual) {
 return actual == fputc(character, reference) && actual == EOF;
}

/* Apply the actual unlocked clearer to the independent reference, with the caller's lock held. */
void query_clear_reference(FILE *reference) { clearerr_unlocked(reference); }

/* Clearing must reset both indicators immediately, before any seek or subsequent input can mask the result. */
bool query_clean(FILE *stream) { return feof(stream) == 0 && ferror(stream) == 0; }

/* Reuse the stock joined second-thread lock observer; no thread outlives either File borrow. */
int query_other_lock(FILE *stream) { return fixture_other_lock(stream); }

/* Observe closure only; this function never closes or adopts a stream-owned descriptor. */
bool query_descriptor_closed(int descriptor) {
 int saved_errno = errno;
 errno = 0;
 int result = fcntl(descriptor, F_GETFD);
 bool closed = descriptor >= 0 && result == -1 && errno == EBADF;
 errno = saved_errno;
 return closed;
}

/* The original stream and independent reference must both be closed by their Wove owners. */
bool query_all_closed(void) {
 return query_descriptor_closed(query_descriptors[0]) && query_descriptor_closed(query_descriptors[1]);
}
#endif
