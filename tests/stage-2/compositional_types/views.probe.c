// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#undef main

// Scalar and array reborrows leave the header's byte owner for recursive cleanup.
#define WOVE_TRACK_ARRAYS 1
#define WOVE_TRACK_ELEMENTS 2
#define WOVE_TRACK_ELEMENT_SIZE 1
#include "../../support/array_tracking.h"
