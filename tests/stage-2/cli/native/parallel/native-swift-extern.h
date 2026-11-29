// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_FIXTURE_SWIFT_EXTERN_H
#define WOVE_FIXTURE_SWIFT_EXTERN_H

typedef struct fixture_stream *fixture_handle;

#if defined(WOVE_FIXTURE_WRONG_ATTRIBUTE)
extern fixture_handle fixture_slot __attribute__((aligned(8)));
#else
extern fixture_handle fixture_slot __attribute__((swift_attr("nonisolated(unsafe)")));
#endif
extern fixture_handle fixture_slot_similar __attribute__((swift_attr("nonisolated(unsafe)")));

#define fixture_current fixture_slot

int fixture_stream_read(fixture_handle stream);
int fixture_stream_close(fixture_handle stream);

#endif
