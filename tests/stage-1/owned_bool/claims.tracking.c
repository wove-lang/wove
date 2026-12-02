// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stdbool.h>

// Both normal and early returns retire the same original Boolean array and descriptor.
#define WOVE_TRACK_ARRAYS 2
#define WOVE_TRACK_ELEMENTS 4
#define WOVE_TRACK_ELEMENT_SIZE sizeof(bool)
#include "../../support/array_tracking.h"
