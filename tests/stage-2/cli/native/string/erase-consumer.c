/* Copyright (c) 2026 wove contributors */
/* SPDX-License-Identifier: MIT OR Apache-2.0 */
#include <stdint.h>

extern int32_t ErasePrefix(uint32_t count);

/* Call the public Wove library ABI for zero, one byte, partial and exact-capacity erasure. */
int main(void) {
 const uint32_t counts[] = {0, 1, 6, 13};
 /* Every call owns fresh binary backing; the Wove result also proves the exclusive loan ended. */
 for (uint32_t index = 0; index < sizeof counts / sizeof counts[0]; ++index) {
  /* A count-specific result identifies the observable contract that failed. */
  if (ErasePrefix(counts[index]) != 42) {
   return (int)index + 1;
  }
 }
 return 42;
}
