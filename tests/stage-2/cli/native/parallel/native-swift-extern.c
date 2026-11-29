// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include "native-swift-extern.h"

struct fixture_stream {
    int value;
};

static struct fixture_stream storage = {21};
fixture_handle fixture_slot = &storage;

// Read the underlying object through the borrowed pointer.
int fixture_stream_read(fixture_handle stream) {
    return stream->value;
}

// Keep the release declared by the bridge available to the linker.
int fixture_stream_close(fixture_handle stream) {
    return stream == &storage;
}
