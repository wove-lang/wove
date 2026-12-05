// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_RECORD_VALUE_API_H
#define WOVE_RECORD_VALUE_API_H
#include "types.h"
#include <stdlib.h>
extern ValuePair forbidden;
// A C record count is a legal value but not a Wove scalar extent operand.
static inline int record_count(unsigned char *bytes, ValuePair count) { return count.first + (bytes != NULL); }
// C can copy a pointer field, but Wove must not treat a declared owning field as a plain value.
static inline int value_owned_field(ValueOwnedField value) { return value.owner ? value.owner->value : 0; }
// Array snapshots remain a separate native result contract from one by-value parameter.
static inline ValuePair *value_pair_array(void) {
 static ValuePair values[1] = {{1,2}};
 return values;
}
static int value_phase;
static int value_macro_calls;
#define VALUE_PAIR_SUM(value) ((value).first + (value).second)
// A macro operand with effects must be captured once before native expansion reads its fields.
static inline ValuePair value_macro_pair(void) {
 if (value_macro_calls++ != 0) abort();
 return (ValuePair){20,22};
}
// Return a plain value for subsequent local-copy and parameter tests.
static inline ValuePair value_pair(int first, int second) { return (ValuePair){first, second}; }
// Mutate only the callee's copy; the original local must remain unchanged.
static inline int value_sum(ValuePair pair) {
 int sum = pair.first + pair.second;
 pair.first = 999;
 pair.second = 888;
 return sum;
}
// Make argument ordering observable without relying on C's argument evaluation order.
static inline ValuePair value_step(int token) {
 if (token != value_phase + 1) abort();
 ++value_phase;
 return (ValuePair){token, token * 10};
}
// Both factory effects must precede native entry and arrive exactly once in order.
static inline int value_ordered(ValuePair left, ValuePair right) {
 if (value_phase != 2 || left.first != 1 || left.second != 10 || right.first != 2 || right.second != 20) return 1;
 value_phase = 3;
 return 42;
}
// Use a mixed native aggregate with inline bytes so Clang owns register/stack ABI choices.
static inline ValueLarge value_large(void) {
 ValueLarge value = {UINT64_C(0xfedcba9876543210), 2.5, {1,2,3,4,5}};
 return value;
}
// Consume a larger copy while also retaining neighboring scalar arguments.
static inline int value_large_check(int before, ValueLarge value, int after) {
 if (before != 11 || after != 17 || value.stamp != UINT64_C(0xfedcba9876543210) || value.weight != 2.5) return 1;
 for (unsigned i = 0; i < sizeof(value.bytes); ++i) if (value.bytes[i] != i + 1) return 2;
 value.stamp = 0;
 value.weight = -1;
 return 42;
}
// Return a complete record whose implementation fields stay opaque to Wove.
static inline ValueOpaque value_opaque(void) {
 return (ValueOpaque){{3,4,5,6,7,8,9}};
}
// The native callee reads its real complete type rather than a guessed Wove byte layout.
static inline int value_opaque_sum(ValueOpaque value) {
 int sum = 0;
 for (unsigned i = 0; i < sizeof(value.hidden) / sizeof(value.hidden[0]); ++i) sum += value.hidden[i];
 return sum;
}
// This valid native signature exists to hold a mutable loan before a later value argument.
static inline int value_conflict(ValuePair *place, ValuePair value) { return place->first + value.second; }
// An owner remains a distinct consuming pointer contract, never a record copy.
static inline ValueOwner *value_owner(void) { return calloc(1, sizeof(ValueOwner)); }
// Release only the pointer returned by this fixture's owner constructor.
static inline void value_drop(ValueOwner *owner) { free(owner); }
#endif
