/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include "oracle.h"
#if defined(WOVE_BULK_REFERENCE)
#include "lock-oracle.h"
#include <stdint.h>
#include <string.h>
static unsigned char expected[12];
static size_t test_length, test_start, test_extent, test_size, expected_items;
static int expected_errno, expected_eof, expected_error;
static long expected_position;
static int descriptors[2] = {-1, -1};

/* Seed independent fixture-owned read streams with binary data and a partial final item. */
FILE *bulk_read_open(void) {
 static const unsigned char data[] = {0, 255, 1, 2, 3, 4, 5};
 FILE *stream = tmpfile();
 if (stream == NULL) return NULL;
 /* Setup failure releases this exact stream before ownership can reach Wove. */
 if (fwrite(data, 1, sizeof data, stream) != sizeof data) {
  fclose(stream);
  return NULL;
 }
 rewind(stream);
 return stream;
}

/* Return an empty owned output stream without using any inherited descriptor. */
FILE *bulk_write_open(void) { return tmpfile(); }

/* Create a private write-only stream for a legitimate native read error. */
FILE *bulk_read_error_open(void) {
 FILE *stream = fopen("bulk-read-error.tmp", "w");
 /* Separate opens own separate inodes; no fixture pathname survives successful setup. */
 if (stream != NULL && unlink("bulk-read-error.tmp") != 0) {
  fclose(stream);
  return NULL;
 }
 return stream;
}

/* Release the pre-stream descriptor before creating the private read-only File owner. */
FILE *bulk_write_error_open(void) {
 char path[] = "wove-bulk-output-XXXXXX";
 int descriptor = mkstemp(path);
 if (descriptor < 0) return NULL;
 if (close(descriptor) != 0) { unlink(path); return NULL; }
 FILE *stream = fopen(path, "r");
 /* Failed cleanup cannot transfer a live stream or leave the owned path unhandled. */
 if (unlink(path) != 0) {
  if (stream != NULL) fclose(stream);
  return NULL;
 }
 return stream;
}

/* Preserve the full actual native size_t maximum, including its high bits. */
size_t bulk_max(void) { return SIZE_MAX; }

/* Two times this actual native value would wrap the unsigned product to zero. */
size_t bulk_top(void) { return SIZE_MAX / 2 + 1; }

/* Retain integers only; both stream close responsibilities stay with Wove. */
void bulk_remember(FILE *stream, FILE *reference) {
 descriptors[0] = fileno(stream);
 descriptors[1] = fileno(reference);
}

/* Observe owner cleanup before any subsequent stream allocation could reuse the descriptors. */
bool bulk_closed(void) {
 int saved_errno = errno;
 bool closed = true;
 /* Each remembered descriptor came from a distinct fixture-owned stream. */
 for (unsigned index = 0; index < 2; ++index) {
  errno = 0;
  if (descriptors[index] < 0 || fcntl(descriptors[index], F_GETFD) != -1 || errno != EBADF) closed = false;
 }
 errno = saved_errno;
 return closed;
}

/* Reuse the stock joined second-thread lock observer without retaining a File pointer. */
int bulk_other_lock(FILE *stream) { return fixture_other_lock(stream); }

/* Bound this oracle's fixed storage and allow either zero operand without narrowing the other. */
static bool prepare(const unsigned char *bytes, size_t length, size_t start, size_t size, size_t count) {
 if (length > sizeof expected || start > length || (size != 0 && count > (length - start) / size)) return false;
 test_length = length;
 test_start = start;
 test_extent = size * count;
 test_size = size;
 memcpy(expected, bytes, length);
 return true;
}

/* Capture actual native counts, errno and indicators before the Wove operation runs. */
static void capture(FILE *reference, size_t items, int observed_errno) {
 expected_items = items;
 expected_errno = observed_errno;
 expected_eof = feof(reference) != 0;
 expected_error = ferror(reference) != 0;
 expected_position = expected_error ? 0 : ftell(reference);
 errno = EDOM;
}

/* Call actual fread_unlocked with complete native operands under the caller-held reference lock. */
bool bulk_prepare_read(FILE *reference, const unsigned char *bytes, size_t length, size_t start, size_t size, size_t count) {
 if (!prepare(bytes, length, start, size, count)) return false;
 errno = EDOM;
 size_t items = fread_unlocked(expected + start, size, count, reference);
 int observed_errno = errno;
 capture(reference, items, observed_errno);
 return items <= count && (size == 0 ? items == 0 : items <= test_extent / size);
}

/* Check raw item counts/state without inventing a position after a failed I/O operation. */
static bool same_state(FILE *stream, size_t actual, int observed_errno) {
 return actual == expected_items && observed_errno == expected_errno &&
  (feof(stream) != 0) == expected_eof && (ferror(stream) != 0) == expected_error &&
  (expected_error || ftell(stream) == expected_position);
}

/* Completed elements and outer guards are defined; a partial item's contents stay native-defined. */
bool bulk_observe_read(FILE *stream, const unsigned char *bytes, size_t length, size_t actual) {
 int observed_errno = errno;
 size_t after = test_start + test_extent;
 size_t completed = expected_items * test_size;
 return length == test_length && same_state(stream, actual, observed_errno) &&
  memcmp(bytes, expected, test_start) == 0 &&
  memcmp(bytes + after, expected + after, test_length - after) == 0 &&
  memcmp(bytes + test_start, expected + test_start, completed) == 0;
}

/* Use the actual fwrite_unlocked and original input bytes for the independent native path. */
bool bulk_prepare_write(FILE *reference, const unsigned char *bytes, size_t length, size_t start, size_t size, size_t count) {
 if (!prepare(bytes, length, start, size, count)) return false;
 errno = EDOM;
 size_t items = fwrite_unlocked(bytes + start, size, count, reference);
 int observed_errno = errno;
 capture(reference, items, observed_errno);
 return items <= count && (size == 0 ? items == 0 : items <= test_extent / size);
}

/* Compare the complete result and unchanged input, then independently read successful output as bytes. */
bool bulk_observe_write(FILE *stream, FILE *reference, const unsigned char *bytes, size_t length, size_t actual) {
 int observed_errno = errno;
 if (length != test_length || !same_state(stream, actual, observed_errno) || memcmp(bytes, expected, test_length) != 0) return false;
 if (expected_error) return true;
 if (fflush(stream) != 0 || fflush(reference) != 0) return false;
 rewind(stream);
 rewind(reference);
 size_t completed = expected_items * test_size;
 /* Only successfully written full elements are promised by the native return count. */
 for (size_t index = 0; index < completed; ++index) {
  if (fgetc(stream) != expected[test_start + index] || fgetc(reference) != expected[test_start + index]) return false;
 }
 return fgetc(stream) == EOF && fgetc(reference) == EOF;
}

/* Scalar results remain usable after the original byte view becomes writable again. */
bool bulk_count_matches(size_t actual) { return actual == expected_items; }
#endif
