/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include "fdopen-oracle.h"
#include <errno.h>
#include <stdint.h>
#include <unistd.h>

extern int32_t AdoptFile(int32_t descriptor, uint32_t which, int32_t expected_errno);

/* Capture native status/errno and the same stream operations on an independent real descriptor. */
static bool native_reference(int descriptor, uint32_t which, int *observed_errno) {
 const char *mode = which == 3 ? "?" : which == 4 ? "w+" : "r+";
 errno = EDOM;
 FILE *stream = fdopen(descriptor, mode);
 *observed_errno = errno;
 /* Native failure retains the descriptor for caller cleanup. */
 if (which == 3) {
  bool retained = !stream && fdopen_descriptor_open(descriptor);
  if (stream) { (void)fclose(stream); }
  else { (void)close(descriptor); }
  return retained;
 }
 /* A failed setup owns no stream and leaves its actual descriptor with this caller. */
 if (!stream) { (void)close(descriptor); return false; }
 bool valid = fileno(stream) == descriptor && fgetc(stream) == 255;
 /* Early cleanup reads once; other paths exercise compatible positioning, writes and reads. */
 if (which != 1) {
  valid = valid && fseek(stream, 0, SEEK_SET) == 0 && fputc(81, stream) == 81 && fflush(stream) == 0;
  rewind(stream);
  valid = valid && fgetc(stream) == 81;
 }
 return fclose(stream) == 0 && valid;
}

/* Compare lifecycle and data through owned descriptors, never guessed fd numbers or scheduling delays. */
static bool exercise(uint32_t which) {
 int native = fdopen_new_descriptor();
 if (native < 0) { return false; }
 int observer = dup(native);
 if (observer < 0) { (void)close(native); return false; }
 int expected_errno = 0;
 bool valid = native_reference(native, which, &expected_errno);
 valid = valid && !fdopen_descriptor_open(native) && fdopen_contents(observer, which != 1 && which != 3);
 valid = close(observer) == 0 && valid;
 if (!valid) { return false; }

 int descriptor = fdopen_new_descriptor();
 if (descriptor < 0) { return false; }
 observer = dup(descriptor);
 if (observer < 0) { (void)close(descriptor); return false; }
 int32_t result = AdoptFile(descriptor, which, expected_errno);
 bool retained = fdopen_descriptor_open(descriptor);
 valid = result == 42 && retained == (which == 3) && fdopen_contents(observer, which != 1 && which != 3);
 /* Only a failed adoption leaves caller-owned storage to close; unexpected surviving owned fds are also cleaned. */
 if (retained) { valid = close(descriptor) == 0 && valid; }
 valid = close(observer) == 0 && valid;
 return valid;
}

/* One public ABI executable covers normal, early, explicit-close, native-failure and nontruncating w+ paths. */
int main(void) {
 for (uint32_t which = 0; which < 5; ++which) {
  if (!exercise(which)) { return (int)which + 1; }
 }
 return 42;
}
