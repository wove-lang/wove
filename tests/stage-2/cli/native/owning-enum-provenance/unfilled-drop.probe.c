// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0

#include <stdint.h>

// An unfilled lexical record owns no active payload, descriptor or backing at scope exit.
#define WOVE_TRACK_ARRAYS 0
#define WOVE_TRACK_ELEMENTS 1
#define WOVE_TRACK_ELEMENT_SIZE sizeof(uint32_t)
#include "../../../../support/array_tracking.h"
