// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include "native-asm-object.h"

struct fixture_object_data {
    int value;
};

static struct fixture_object_data storage = {2};

// Export the assembler symbol used by the borrowed external object.
fixture_handle fixture_linked_object = &storage;

// Read through the actual linked borrow.
int fixture_read_object(fixture_handle object) {
    return object->value;
}

// Provide the release declaration required by the bridge's native type.
int fixture_release_object(fixture_handle object) {
    return object == &storage;
}
