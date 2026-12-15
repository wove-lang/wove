// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include "oracle.h"
#include <errno.h>
#include <locale.h>
#include <string.h>
#if defined(WOVE_UNLOCKED_CHARACTER_IO)
#include <unistd.h>
#endif
static FILE *reference_stream;
static FILE *actual_stream;
static const TestElement *actual_output;
static TestElement expected_output[8];
static TestElement *expected_pointer;
static size_t output_length;
static size_t output_start;
static size_t output_capacity;
static int expected_errno;
static int expected_eof;
static int expected_error;
static long expected_position;
static int expected_close;

// Give both direct C and Wove calls the same native conversion locale in this isolated process.
bool input_setup(void) { return setlocale(LC_ALL, "C") != NULL; }

// Seed an independently owned stream through the matching native byte/wide interface.
static FILE *seed_stream(uint32_t index) {
 FILE *stream = index == 4 ? fopen("input-error.tmp", "w") : tmpfile();
 // A failed native open owns no stream and cannot be oriented or read.
 if (stream == NULL) { return NULL; }
#if defined(WOVE_INPUT_WIDE)
 (void)fwide(stream, 1);
#endif
 #if defined(WOVE_INPUT_UNLOCKED)
 const unsigned int ordinary[] = {65, 255, 67, 68, 69, 10};
#else
 const unsigned int ordinary[] = {65, 66, 67, 68, 69, 10};
#endif
 const unsigned int newline[] = {65, 10};
 const unsigned int partial[] = {88, 89};
 const unsigned int embedded[] = {65, 0, 66, 10};
 const unsigned int *data = ordinary;
 size_t count = sizeof ordinary / sizeof ordinary[0];
 // These are fixture-owned data cases, not a header or platform availability matrix.
 switch (index) {
  case 0: data = newline; count = sizeof newline / sizeof newline[0]; break;
  case 2: count = 0; break;
  case 3: data = partial; count = sizeof partial / sizeof partial[0]; break;
  case 4: return stream;
  case 5: data = embedded; count = sizeof embedded / sizeof embedded[0]; break;
  default: break;
 }
 // Native update-stream sequencing and stream orientation remain intact before the read.
 for (size_t i = 0; i < count; ++i) {
#if defined(WOVE_INPUT_WIDE)
  const bool written = fputwc((wchar_t)data[i], stream) != WEOF;
#else
  const bool written = fputc((int)data[i], stream) != EOF;
#endif
  // Clean up this exact fixture-owned stream if native setup failed.
  if (!written) { (void)fclose(stream); return NULL; }
 }
 rewind(stream);
 return stream;
}

// Return one actual stream owner and retain a separate native-reference owner for this case.
FILE *input_open(uint32_t index) {
 reference_stream = seed_stream(index);
 FILE *actual = seed_stream(index);
 // No partially created native reference may survive a failed setup.
 if (reference_stream == NULL || actual == NULL) {
  if (reference_stream != NULL) { (void)fclose(reference_stream); reference_stream = NULL; }
  if (actual != NULL) { (void)fclose(actual); }
  return NULL;
 }
 return actual;
}

// Derive explicit native int counts from the fixture's small actual buffer.
int input_capacity(uint32_t index) { return index == 1 ? 3 : (index == 5 ? 6 : 5); }

// Run the native reference from the same initialized bytes/elements, explicit count and stream state.
bool input_prepare(FILE *stream, const TestElement *output, size_t length, size_t start, int capacity) {
 // Validate only this oracle's actual owned storage before indexing or copying it.
 if (length > sizeof expected_output / sizeof expected_output[0] || start > length ||
     capacity < 0 || (size_t)capacity > length - start || reference_stream == NULL) {
  // Failed preparation still releases the oracle's private reference owner.
  if (reference_stream != NULL) { (void)fclose(reference_stream); reference_stream = NULL; }
  return false;
 }
 actual_stream = stream;
 actual_output = output;
 output_length = length;
 output_start = start;
 output_capacity = (size_t)capacity;
 memcpy(expected_output, output, length * sizeof output[0]);
 errno = EDOM;
#if defined(WOVE_INPUT_WIDE)
 TestElement *result = fgetws(expected_output + start, capacity, reference_stream);
#elif defined(WOVE_INPUT_UNLOCKED)
 flockfile(reference_stream);
 errno = EDOM;
 TestElement *result = fgets_unlocked(expected_output + start, capacity, reference_stream);
 int native_errno = errno;
 funlockfile(reference_stream);
 errno = native_errno;
#else
 TestElement *result = fgets(expected_output + start, capacity, reference_stream);
#endif
 expected_errno = errno;
 expected_pointer = result == NULL ? NULL : (TestElement *)output + start;
 expected_eof = feof(reference_stream) != 0;
 expected_error = ferror(reference_stream) != 0;
 expected_position = expected_error ? 0 : ftell(reference_stream);
 errno = EDOM;
 return result == NULL || result == expected_output + start;
}

// Preserve pointer/null, errno, stream state and successful original buffer contents; failure interior remains native-defined.
bool input_observe(TestElement *result) {
 const int actual_errno = errno;
 const size_t after = output_start + output_capacity;
 const bool same = result == expected_pointer && actual_errno == expected_errno &&
  (feof(actual_stream) != 0) == expected_eof && (ferror(actual_stream) != 0) == expected_error &&
  (expected_error || ftell(actual_stream) == expected_position) &&
  memcmp(actual_output, expected_output, output_start * sizeof actual_output[0]) == 0 &&
  memcmp(actual_output + after, expected_output + after, (output_length - after) * sizeof actual_output[0]) == 0 &&
  (result == NULL || memcmp(actual_output + output_start, expected_output + output_start,
   output_capacity * sizeof actual_output[0]) == 0);
 expected_close = fclose(reference_stream);
 reference_stream = NULL;
 errno = actual_errno;
 return same;
}

// The original caller buffer pointer survives closing its unrelated stream owner.
bool input_pointer(TestElement *result) { return result == expected_pointer; }

// Compare close behavior without converting the native result or manufacturing a new owner.
bool input_close_status(int status) { return status == expected_close; }

#if defined(WOVE_UNLOCKED_CHARACTER_IO)
// Reuse the existing write-only fixture construction without creating a new selector domain.
FILE *unlocked_writeonly(void) {
 FILE *stream = seed_stream(4);
 // Each error stream owns a separate inode as well as a separate File/descriptor.
 if (stream != NULL && unlink("input-error.tmp") != 0) {
  fclose(stream);
  return NULL;
 }
 return stream;
}
#endif
