// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include "native.h"
#include <stdlib.h>
struct TestStream { int value; };
static wchar_t *expected;
static bool closed;
// Create a real independently owned resource for the borrowed native argument.
struct TestStream *test_open(void) {
 struct TestStream *result = malloc(sizeof *result);
 if (result != NULL) { result->value = 42; }
 closed = false;
 return result;
}
// Close only the original resource, independently of the caller buffer's pointer result.
void test_close(struct TestStream *stream) { free(stream); closed = true; }
// Read through the stream while writing original typed wchar_t storage.
wchar_t *test_read(wchar_t *output, int count, struct TestStream *stream) {
 if (count < 2) { return NULL; }
 output[0] = (wchar_t)stream->value;
 output[1] = L'\0';
 expected = output;
 return output;
}
// Observe only the actual pointer; no resource access occurs after close.
bool test_pointer(wchar_t *result) { return result == expected; }
// Distinguish an actual close from a skipped consume call.
bool test_closed(void) { return closed; }

// Separate the ordinary owned-handle loan from a retained result.
int test_scalar(wchar_t *output, int count, struct TestStream *stream) {
 return test_read(output, count, stream) == output ? 42 : 1;
}
// Separate the typed wide lender from the additional borrowed resource.
wchar_t *test_without_stream(wchar_t *output, int count) {
 if (count < 2) { return NULL; }
 output[0] = 42; output[1] = 0; expected = output; return output;
}
// Check the same composition independently of native wide elements.
char *test_read_bytes(char *output, int count, struct TestStream *stream) {
 if (count < 2) { return NULL; }
 output[0] = (char)stream->value; output[1] = 0; return output;
}

static int steps;
// An observable operand determines the original explicit count exactly once.
int test_step(void) { ++steps; return 3; }
// Report external operand execution without instrumenting generated implementation details.
int test_steps(void) { return steps; }
// Consume a resource as a later operand under the existing native handoff contract.
int test_close_result(struct TestStream *stream) { test_close(stream); return 42; }
// The resource must remain readable through the complete native call.
wchar_t *test_ordered(wchar_t *output, int count, struct TestStream *stream, int later) {
 (void)later; return test_read(output, count, stream);
}
// Reversing operand positions must preserve stale-resource failures.
wchar_t *test_reversed(wchar_t *output, int count, int early, struct TestStream *stream) {
 (void)early; return test_read(output, count, stream);
}

// Supply an initialized native null resource; its ordinary active-owner guard must reject access.
struct TestStream *test_null(void) { return NULL; }
