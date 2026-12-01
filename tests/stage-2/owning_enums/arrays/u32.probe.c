// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stdint.h>

// Six independent owners cross matching, early exit, discard, lexical drop, and helper return.
#define WOVE_TRACK_ARRAYS 6
#define WOVE_TRACK_ELEMENTS 42
#define WOVE_TRACK_ELEMENT_SIZE sizeof(uint32_t)
#include "../../../support/array_tracking.h"
