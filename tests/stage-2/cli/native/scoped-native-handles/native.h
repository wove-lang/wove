// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include <wchar.h>
#include <stdbool.h>
struct TestStream;
struct TestStream *test_open(void);
void test_close(struct TestStream *stream);
wchar_t *test_read(wchar_t *output, int count, struct TestStream *stream);
bool test_pointer(wchar_t *result);
bool test_closed(void);

int test_scalar(wchar_t *output, int count, struct TestStream *stream);
wchar_t *test_without_stream(wchar_t *output, int count);
char *test_read_bytes(char *output, int count, struct TestStream *stream);

wchar_t *test_ordered(wchar_t *output, int count, struct TestStream *stream, int later);
wchar_t *test_reversed(wchar_t *output, int count, int early, struct TestStream *stream);
int test_close_result(struct TestStream *stream);
int test_step(void);
int test_steps(void);

struct TestStream *test_null(void);
