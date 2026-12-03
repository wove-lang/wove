// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_FUNCTION_VALUES_ABI_H
#define WOVE_FUNCTION_VALUES_ABI_H
#include <stdint.h>

static int32_t wove_callable_hits;

// Invoke the Wove unary function through the declared native function-pointer ABI.
static inline int32_t abi_unary(int32_t (*callback)(int32_t)) {
    return callback(41);
}

// Distinct argument positions must reach the binary Wove callback unchanged.
static inline int32_t abi_binary(int32_t (*callback)(int32_t, int32_t)) {
    return callback(4, 2);
}

// Give the void callback an observable effect without changing the existing stdout contract.
static inline void abi_signal(void) {
    wove_callable_hits += 1;
}

// A no-argument, void callback must execute exactly once through its native type.
static inline int32_t abi_void(void (*callback)(void)) {
    wove_callable_hits = 0;
    callback();
    return wove_callable_hits;
}
#endif
