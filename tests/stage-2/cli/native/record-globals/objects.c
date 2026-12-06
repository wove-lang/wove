// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include "objects.h"
const GlobalPair global_pair = {20, 22};
const GlobalOpaque global_opaque = {UINT64_C(0xfedcba9876543210), 2.5, {3,4,5,6,7,8,9}};
// A call loan must point at the original native object, never at a temporary copy.
int global_original(const GlobalPair *value) {
 return value == &global_pair && value->first == 20 && value->second == 22;
}
// Native by-value arguments retain their exact aggregate ABI and independent storage.
int global_copy(GlobalPair value) {
 int sum = value.first + value.second;
 value.first = 999;
 return sum;
}
// An opaque record loan has the same original-object identity contract.
int global_opaque_original(const GlobalOpaque *value) { return value == &global_opaque; }
// Read complete native fields without exposing or guessing their layout in Wove.
int global_opaque_copy(GlobalOpaque value) {
 int sum = 0;
 // Every hidden member participates in the observed result.
 for (unsigned i = 0; i < sizeof(value.hidden) / sizeof(value.hidden[0]); ++i) { sum += value.hidden[i]; }
 return value.stamp == UINT64_C(0xfedcba9876543210) && value.weight == 2.5 ? sum : 0;
}
// Mutate only a checked local copy; the readonly global must remain unchanged.
void global_change(GlobalPair *value) { value->first = 19; value->second = 23; }

#include "../record-values/types.h"
ValuePair forbidden = {20, 22};
