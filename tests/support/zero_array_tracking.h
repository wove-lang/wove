// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#ifndef WOVE_TEST_ZERO_ARRAY_TRACKING_H
#define WOVE_TEST_ZERO_ARRAY_TRACKING_H

// Let the existing ledger own main and require no descriptors, backings or releases.
#define WOVE_TRACK_ARRAYS 0
#define WOVE_TRACK_ELEMENTS 0
#define WOVE_TRACK_ELEMENT_SIZE 1
#include "array_tracking.h"

// Intercept the following runtime and program after the ledger has bound the real allocator.
#define malloc tracked_malloc
#define calloc tracked_calloc
#define free tracked_free
#define main wove_test_main

#endif
