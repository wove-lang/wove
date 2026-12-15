/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include "flush-oracle.h"
#if defined(WOVE_TEST_FLUSH)
#include "oracle.h"
#include <sys/stat.h>
static int descriptors[4] = {-1, -1, -1, -1};
static int all_result, all_errno, one_result, one_errno;

/* Select the actual native reference at compilation, with no runtime operation selector. */
static int native_flush(FILE *stream) {
#if defined(WOVE_TEST_FLUSH_UNLOCKED)
 return fflush_unlocked(stream);
#else
 return fflush(stream);
#endif
}

/* Return only a successfully configured private fully buffered owned output stream. */
FILE *flush_open(void) {
 FILE *stream = tmpfile();
 if (stream == NULL) return NULL;
 /* Configuration precedes all stream I/O and transfers no owner on failure. */
 if (setvbuf(stream, NULL, _IOFBF, BUFSIZ) != 0) {
  fclose(stream);
  return NULL;
 }
 return stream;
}

/* Save descriptor values without retaining stream pointers or acquiring close responsibilities. */
void flush_remember(FILE *first, FILE *second, FILE *reference, FILE *other_reference) {
 descriptors[0] = fileno(first);
 descriptors[1] = fileno(second);
 descriptors[2] = fileno(reference);
 descriptors[3] = fileno(other_reference);
}

/* Observe all four lexical owners before any later allocation could reuse their descriptors. */
bool flush_closed(void) {
 int saved = errno;
 bool closed = true;
 /* Every integer identifies one distinct fixture-owned stream. */
 for (unsigned index = 0; index < 4; ++index) {
  errno = 0;
  if (descriptors[index] < 0 || fcntl(descriptors[index], F_GETFD) != -1 || errno != EBADF) closed = false;
 }
 errno = saved;
 return closed;
}

/* A joined worker observes locks without retaining any borrowed pointer. */
int flush_other_lock(FILE *stream) { return fixture_other_lock(stream); }

/* Capture native null status on empty streams BEFORE any output for the Wove null call is seeded. */
void flush_prepare_all(void) {
 errno = EDOM;
 all_result = native_flush(NULL);
 all_errno = errno;
}

/* Restore matching incoming errno after fixture setup, immediately before the observed Wove call. */
void flush_reset_errno(void) { errno = EDOM; }

/* Capture a stream-specific native reference without flushing either unrelated output stream. */
void flush_prepare_one(FILE *reference) {
 errno = EDOM;
 one_result = native_flush(reference);
 one_errno = errno;
 errno = EDOM;
}

/* Inspect the private backing without flushing, seeking, or closing its File owner. */
static bool backing_size(FILE *stream, off_t expected) {
 struct stat value;
 return fstat(fileno(stream), &value) == 0 && value.st_size == expected;
}

/* Both private output streams must still contain buffered, unpublished bytes. */
bool flush_pending(FILE *first, FILE *second) {
 return backing_size(first, 0) && backing_size(second, 0);
}

/* Flushing one File publishes exactly its bytes while both unrelated streams stay buffered. */
bool flush_observe_one(FILE *first, FILE *second, FILE *reference, FILE *other_reference, int actual) {
 int observed_errno = errno;
 return actual == one_result && actual == 0 && observed_errno == one_errno &&
  backing_size(first, 1) && backing_size(reference, 1) &&
  backing_size(second, 0) && backing_size(other_reference, 0) &&
  ferror(first) == 0 && ferror(second) == 0 && ferror(reference) == 0 && ferror(other_reference) == 0;
}

/* Read complete private backing bytes without altering the stream's buffered position. */
static bool contents(FILE *stream, unsigned char first, unsigned char second) {
 unsigned char bytes[2];
 return backing_size(stream, 2) && pread(fileno(stream), bytes, sizeof bytes, 0) == 2 &&
  bytes[0] == first && bytes[1] == second && ferror(stream) == 0;
}

/* The explicit native null call must publish all four live streams BEFORE owner closure. */
bool flush_observe_all(FILE *first, FILE *second, FILE *reference, FILE *other_reference, int actual) {
 int observed_errno = errno;
 return actual == all_result && actual == 0 && observed_errno == all_errno &&
  contents(first, 42, 44) && contents(second, 43, 45) &&
  contents(reference, 42, 44) && contents(other_reference, 43, 45);
}
#endif
