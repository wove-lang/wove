/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include "unlocked-io.h"
#if defined(WOVE_UNLOCKED_CHARACTER_IO)
#include "lock-oracle.h"
static int unlocked_descriptors[2] = {-1, -1};

/* Create a fixture-owned read-only File; close only the descriptor that precedes stream adoption. */
FILE *unlocked_readonly(void) {
 char path[] = "wove-unlocked-output-XXXXXX";
 int descriptor = mkstemp(path);
 if (descriptor < 0) return NULL;
 /* No FILE owns this descriptor yet; release it before opening the read-only stream. */
 if (close(descriptor) != 0) { unlink(path); return NULL; }
 FILE *stream = fopen(path, "r");
 /* Setup failure never transfers a live owner or leaves the fixture path behind. */
 if (unlink(path) != 0) {
  if (stream != NULL) fclose(stream);
  return NULL;
 }
 return stream;
}

/* Save integers only, leaving both close obligations with the Wove File owners. */
void unlocked_remember(FILE *stream, FILE *reference) {
 unlocked_descriptors[0] = fileno(stream);
 unlocked_descriptors[1] = fileno(reference);
}

/* Observe owner cleanup before another allocation could reuse either descriptor. */
bool unlocked_closed(void) {
 int saved_errno = errno;
 bool closed = true;
 /* Each remembered descriptor came from a distinct fixture-owned stream. */
 for (unsigned index = 0; index < 2; ++index) {
  errno = 0;
  if (unlocked_descriptors[index] < 0 || fcntl(unlocked_descriptors[index], F_GETFD) != -1 || errno != EBADF) closed = false;
 }
 errno = saved_errno;
 return closed;
}

/* Reuse the existing joined second-thread lock observer without retaining the borrowed File. */
int unlocked_other_lock(FILE *stream) { return fixture_other_lock(stream); }

/* Let native unsigned-byte conversion define the expected int, including 0xff and input EOF. */
int unlocked_byte(int character) { return (unsigned char)character; }

/* Compare the complete actual fputc_unlocked native result using an independent caller-owned stream. */
bool unlocked_write_reference(FILE *reference, int character, int actual) {
 return actual == fputc_unlocked(character, reference);
}

/* Compare actual fgetc_unlocked results as native ints, never narrowed characters or booleans. */
bool unlocked_read_reference(FILE *reference, int actual) { return actual == fgetc_unlocked(reference); }

/* The independent native call uses fixture-known bytes, not the Wove C-string staging path. */
bool unlocked_string_reference(FILE *reference, int actual) {
 const char expected[] = {65, (char)255, 66, 10, 0};
 return actual == fputs_unlocked(expected, reference);
}

/* Empty input retains the native result without fabricating a written-byte count. */
bool unlocked_empty_reference(FILE *reference, int actual) { return actual == fputs_unlocked("", reference); }

/* Read output independently through ordinary stdio, including the original 0xff byte and final EOF. */
bool unlocked_string_contents(FILE *stream, FILE *reference) {
 const unsigned char expected[] = {65, 255, 66, 10};
 /* Both streams were explicitly repositioned after their update-mode output operations. */
 for (unsigned index = 0; index < sizeof expected; ++index) {
  if (fgetc(stream) != expected[index] || fgetc(reference) != expected[index]) return false;
 }
 return fgetc(stream) == EOF && fgetc(reference) == EOF;
}

/* Preserve EOF/error distinctions and stream sequencing across the two native paths. */
bool unlocked_states(FILE *stream, FILE *reference) {
 return (feof(stream) != 0) == (feof(reference) != 0) &&
  (ferror(stream) != 0) == (ferror(reference) != 0) && ftell(stream) == ftell(reference);
}
#endif
