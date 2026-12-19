// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include "scalar-borrow.h"
#include <stddef.h>
static int32_t recorded;

// Read the actual incoming native object, allowing argument-dependent Wove receivers.
int32_t borrow_read(const int *value) { return *value; }

// Record a void receiver's useful observation in this single native translation unit.
void borrow_record(int32_t value) { recorded = value; }

// Reenter a receiver with fresh stack objects; earlier invocation storage remains live.
int32_t borrow_invoke(int32_t (*callback)(const int *, const int *, int32_t), int32_t depth) {
    const int left = 19, right = 23;
    return callback(&left, &right, depth);
}

// Check original arguments, same-address readonly aliases, repeated calls and a void result.
int32_t borrow_exercise(int32_t (*callback)(const int *, const int *, int32_t), void (*notify)(const int *)) {
    const int left = 19, right = 23, other = 7;
    // Repeated invocations must read each current pair rather than cache an earlier result.
    for (int i = 0; i < 3; ++i) {
        // Both actual objects and readonly same-address aliases retain their native values.
        if (callback(&left, &right, 0) != 42 || callback(&left, &left, 0) != 38 || callback(&other, &right, 0) != 30) {
            return 1;
        }
    }
    // Two nested native-to-Wove-to-native reentries must not invalidate outer reads.
    if (callback(&left, &right, 2) != 42) { return 2; }
    recorded = 0;
    notify(&right);
    // A nonretaining void receiver can observe its pointer through an ordinary helper.
    if (recorded != 23) { return 3; }
    return 42;
}

// Callback-slot nullability does not make any invocation's pointee nullable.
int32_t borrow_nullable(int32_t (*callback)(const int *, const int *, int32_t)) {
    return callback == NULL ? 17 : borrow_invoke(callback, 0);
}

// Preserve a noninteger native scalar reference and its exact double result ABI.
double borrow_real_read(const double *value) { return *value; }

// Invoke a floating-point receiver against a real initialized native object.
int32_t borrow_real(double (*callback)(const double *)) {
    const double value = 42.5;
    return callback(&value) == value ? 42 : 4;
}

// Violate the authored present-pointee precondition to exercise the adapter's existing native guard.
int32_t borrow_null_pointee(int32_t (*callback)(const int *, const int *, int32_t)) {
    const int value = 42;
    return callback(NULL, &value, 0);
}

// Heterogeneous reference and value operands preserve their exact original ABI order.
int32_t borrow_mixed(double (*callback)(const int *, const double *, int32_t)) {
    const int left = 19;
    const double right = 23.5;
    return callback(&left, &right, 0) == 42.5 ? 42 : 5;
}

// Supply a valid pair, an absent slot or a slot without a record.
int32_t borrow_slots(int32_t (*callback)(const struct scored **, const struct scored **), int32_t mode) {
    // The private selection control permits a null callback.
    if (!callback) return 0;
    const struct scored a = {19}, b = {23};
    const struct scored *left = &a, *right = mode == 2 ? NULL : &b;
    return callback(mode == 1 ? NULL : &left, &right);
}
