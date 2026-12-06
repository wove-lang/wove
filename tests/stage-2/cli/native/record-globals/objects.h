// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_NATIVE_RECORD_GLOBALS_H
#define WOVE_NATIVE_RECORD_GLOBALS_H
#include <stdint.h>
typedef struct { int32_t first, second; } GlobalPair;
typedef struct { uint64_t stamp; double weight; int hidden[7]; } GlobalOpaque;
typedef struct GlobalIncomplete GlobalIncomplete;
extern const GlobalPair global_pair;
extern const GlobalOpaque global_opaque;
extern const GlobalIncomplete global_incomplete;
int global_original(const GlobalPair *value);
int global_copy(GlobalPair value);
int global_opaque_original(const GlobalOpaque *value);
int global_opaque_copy(GlobalOpaque value);
void global_change(GlobalPair *value);
#endif
