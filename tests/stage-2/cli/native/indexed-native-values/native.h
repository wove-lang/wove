// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_INDEXED_NATIVE_VALUES_H
#define WOVE_INDEXED_NATIVE_VALUES_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
typedef unsigned long NativeNumber;
typedef long double NativeReal;
typedef struct { long double alignment; int value; } NativeRecord;
// Write through the original exact scalar address and require native alignment.
static inline bool fixture_number(NativeNumber *target, uint32_t value) {
    if ((uintptr_t)target % _Alignof(NativeNumber)) return false;
    *target = value;
    return true;
}
// Construct the exact native floating value for the fixture's initialized storage.
static inline NativeReal fixture_real_value(uint32_t value) { return value; }
// Compare the native floating representation without narrowing its ABI.
static inline bool fixture_real_is(NativeReal value, uint32_t expected) { return value == expected; }
// Write the original floating slot with its target-defined alignment.
static inline bool fixture_real(NativeReal *target, uint32_t value) {
    if ((uintptr_t)target % _Alignof(NativeReal)) return false;
    *target = value;
    return true;
}
// Mutate the original complete native record, whose private alignment field remains opaque to Wove.
static inline bool fixture_record(NativeRecord *target, int value) {
    if ((uintptr_t)target % _Alignof(NativeRecord)) return false;
    target->value = value;
    return true;
}
// Read the actual native record after the indexed output has returned.
static inline int fixture_record_value(NativeRecord value) { return value.value; }
// Exercise the common builtin scalar place independently of native alias names.
static inline bool fixture_builtin(uint32_t *target, uint32_t value) { *target = value; return true; }
// Keep two original operands explicit for overlapping-loan rejection controls.
static inline bool fixture_pair(NativeNumber *left, const NativeNumber *right) { *left = *right; return true; }
// An original bounds guard must reject before this observer enters C.
static inline int fixture_forbidden(NativeRecord *value) { (void)value; fputs("forbidden native entry\n", stderr); return 42; }
// Mutate private native bytes and return the original pointer under the authored retained-alias contract.
static inline NativeRecord *fixture_alias(NativeRecord *value) {
    value->alignment = 21.0L;
    value->value = 31;
    return value;
}
// Observe original alignment and private native bytes through the retained opaque result, without Wove pointee authority.
static inline bool fixture_alias_matches(NativeRecord *value) {
    return value && (uintptr_t)value % _Alignof(NativeRecord) == 0
        && value->alignment == 21.0L && value->value == 31;
}
// A caller read after the alias scope ends must observe the original complete native slot, not a copied address.
static inline bool fixture_alias_backing(NativeRecord value) {
    return value.alignment == 21.0L && value.value == 31;
}
#endif
