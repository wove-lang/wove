/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include <stdint.h>
#ifndef WOVE_PUBLIC_HEADER
#define WOVE_PUBLIC_HEADER "libscalars.h"
#endif
#ifndef WOVE_PUBLIC_ENTRY
#define WOVE_PUBLIC_ENTRY Answer
#endif
#include WOVE_PUBLIC_HEADER

/* Private native fixture names must not enter the standalone public header. */
enum { wwgy = 1, wgy0000000prefix = 1 };

/* Require the complete declared scalar ABI and call the actual exported symbol. */
int main(void) {
    int32_t (*entry)(void) = WOVE_PUBLIC_ENTRY;
    return entry();
}
