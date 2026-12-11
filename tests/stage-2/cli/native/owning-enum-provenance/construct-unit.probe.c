// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stdint.h>

// The active owning variant releases its original descriptor and backing exactly once; a unit owns neither.
#define WOVE_TRACK_ARRAYS 0
#define WOVE_TRACK_ELEMENTS 1
#define WOVE_TRACK_ELEMENT_SIZE sizeof(uint32_t)
#include "../../../../support/array_tracking.h"
