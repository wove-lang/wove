// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_ZERO_BUILTINS_H
#define WOVE_ZERO_BUILTINS_H
#include <stdint.h>
// Whole signed integer zero is distinct from the zero bytes inside INT32_MIN.
static inline int32_t zero_i32(int32_t *destination, const int32_t *source) {
 uint32_t count = 0;
 // Copy only the admitted original zero-inclusive prefix.
 do { destination[count] = source[count]; } while (source[count++] != 0);
 return count == 2 && destination[0] == INT32_MIN && destination[1] == 0 ? 42 : 1;
}
// Byte arrays share the same generic relation while retaining their unsigned native identity.
static inline int32_t zero_u8(uint8_t *destination, const uint8_t *source) {
 uint32_t count = 0;
 // The first actual zero, rather than high unsigned data, ends the prefix.
 do { destination[count] = source[count]; } while (source[count++] != 0);
 return count == 2 && destination[0] == UINT8_MAX && destination[1] == 0 ? 42 : 2;
}
#endif
