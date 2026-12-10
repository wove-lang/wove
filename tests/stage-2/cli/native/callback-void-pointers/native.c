// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include "native.h"
#include <stddef.h>

// Read the actual initialized native scalar supplied by this invocation.
int callback_read(const int *value) { return *value; }

// Preserve a noninteger native scalar's original value and exact result ABI.
double callback_real_read(const double *value) { return *value; }

// Lend two original stack objects through the erased native callback ABI.
int callback_erased(int (*receive)(const void *, const void *), int depth) {
    const int left = 19 + depth, right = 23;
    return receive(&left, &right);
}

// The same semantic receiver also fits this distinct exact typed native callback ABI.
int callback_typed(int (*receive)(const int *, const int *), int depth) {
    const int left = 19 + depth, right = 23;
    return receive(&left, &right);
}

// Erasure belongs to one ordered leaf, independently of another leaf with the same semantic type.
int callback_mixed(int (*receive)(const void *, const int *), int depth) {
    const int left = 19 + depth, right = 23;
    return receive(&left, &right);
}

// Repeated reads and aliases must stay useful across all three exact native contracts.
int callback_probe(int (*erased)(const void *, const void *), int (*typed)(const int *, const int *), int (*mixed)(const void *, const int *)) {
    const int left = 19, right = 23, other = 7;
    // Each callback observes current objects and readonly same-address aliases.
    for (int i = 0; i < 3; ++i) {
        // All signatures are assigned directly by the generated native consumer, without function-pointer casts.
        if (erased(&left, &right) != 42 || typed(&left, &left) != 38 || mixed(&other, &right) != 30) {
            return 1;
        }
    }
    // Nested Wove-to-native reentry must preserve every still-live outer input.
    if (callback_erased(erased, 2) != 44 || callback_typed(typed, 2) != 44 || callback_mixed(mixed, 2) != 44) {
        return 2;
    }
    return 42;
}

// Violate the authored present-pointee precondition to exercise the existing null guard.
int callback_null(int (*receive)(const void *, const void *)) {
    const int right = 23;
    return receive(NULL, &right);
}

// Invoke a readonly erased pointer to an actual initialized double, not an integer-shaped surrogate.
int callback_real(double (*receive)(const void *)) {
    const double value = 42.5;
    return receive(&value) == value ? 42 : 3;
}
