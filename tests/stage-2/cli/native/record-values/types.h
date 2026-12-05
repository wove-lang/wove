// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_RECORD_VALUE_TYPES_H
#define WOVE_RECORD_VALUE_TYPES_H
#include <stdint.h>
typedef struct { int32_t first, second; } ValuePair;
typedef struct { uint64_t stamp; double weight; uint8_t bytes[5]; } ValueLarge;
typedef struct { int hidden[7]; } ValueOpaque;
typedef struct { int32_t wrong; } ValueWrong;
typedef struct { int value; } ValueOwner;
typedef struct { ValueOwner *owner; } ValueOwnedField;
#endif
