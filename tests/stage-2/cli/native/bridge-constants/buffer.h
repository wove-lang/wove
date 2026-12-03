// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef FIXTURE_BUFFER_H
#define FIXTURE_BUFFER_H
#ifndef FIXTURE_COUNT
#error the count provider must be included before the consumer
#endif
struct fixture_buffer { unsigned char bytes[FIXTURE_COUNT]; };
// Compare the native length and the last byte stored by Wove.
static inline int fixture_verify(const struct fixture_buffer *value) { return sizeof value->bytes == FIXTURE_COUNT && value->bytes[FIXTURE_COUNT - 1] == 42 ? 42 : 1; }
#endif
