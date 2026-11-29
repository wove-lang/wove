// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_FIXTURE_MIXED_PAYLOAD_H
#define WOVE_FIXTURE_MIXED_PAYLOAD_H

typedef struct fixture_stream *fixture_handle;

void *fixture_allocate(unsigned long size) __attribute__((alloc_size(1)));
extern fixture_handle fixture_slot __attribute__((swift_attr("nonisolated(unsafe)")));

int fixture_stream_read(fixture_handle stream);
extern fixture_handle fixture_slot_similar __attribute__((swift_attr("nonisolated(unsafe)")));
int fixture_stream_close(fixture_handle stream);

#define fixture_current fixture_slot

#endif
