// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_SEED_IMPORT_ENVELOPE_H
#define WOVE_SEED_IMPORT_ENVELOPE_H
#include "point.h"
struct seed_envelope { struct seed_point point; };
// Preserve the defining typedef when a consuming bridge selects it under a local alias.
static inline seed_coordinate seed_echo_coordinate(seed_coordinate value) { return value; }
#endif
