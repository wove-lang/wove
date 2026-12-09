// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_NULLABLE_STREAM_OBSERVER_H
#define WOVE_NULLABLE_STREAM_OBSERVER_H
#include <stdint.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

// Observe backing bytes without flushing or seeking the stream under test.
static inline int32_t fixture_stream_bytes(FILE *stream) {
    struct stat value;
    if (fstat(fileno(stream), &value) != 0) { return -1; }
    return (int32_t)value.st_size;
}
#endif
