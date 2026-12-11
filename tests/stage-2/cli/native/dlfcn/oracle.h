// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef LOADER_ORACLE_H
#define LOADER_ORACLE_H
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

// Observe unloads before process exit without calling or replacing a loader operation.
static inline bool fixture_trace(int32_t pairs) {
 FILE *stream = fopen("loader.events", "rb");
 if (!stream) { return false; }
 bool matches = true;
 // Every successful lexical owner must complete exactly one load/unload pair.
 for (int32_t index = 0; index < pairs * 2; ++index) {
  if (fgetc(stream) != (index % 2 == 0 ? 'L' : 'U')) { matches = false; }
 }
 if (fgetc(stream) != EOF) { matches = false; }
 return fclose(stream) == 0 && matches;
}
#endif
