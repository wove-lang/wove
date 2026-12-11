// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_BUILTIN_READONLY_REFERENCES_H
#define WOVE_BUILTIN_READONLY_REFERENCES_H
#include <stdint.h>
#include <stdbool.h>

// Read through the receiver's original address without changing its storage.
static inline uintptr_t fixture_address(const int32_t *value) { return (uintptr_t)value; }

// Exercise direct and erased callbacks with distinct and identical original pointers.
static inline int32_t fixture_callbacks(int32_t (*typed)(const int32_t *, const int32_t *), int32_t (*erased)(const void *, const void *), uintptr_t (*address)(const void *)) {
    int32_t left = 21, right = 21;
    // Every receiver must observe the original object, including shared aliases.
    if (typed(&left, &right) != 42 || erased(&left, &left) != 42 || address(&left) != (uintptr_t)&left) {
        return 1;
    }
    left = 22;
    right = 20;
    return typed(&left, &right) == 42 && erased(&left, &right) == 42 ? 42 : 2;
}

// Retain the distinct bool and floating native representations through readonly callbacks.
static inline int32_t fixture_other(bool (*boolean)(const bool *), double (*real)(const double *)) {
    const bool yes = true;
    const double value = 42.0;
    return boolean(&yes) && real(&value) == value ? 42 : 3;
}
#endif
