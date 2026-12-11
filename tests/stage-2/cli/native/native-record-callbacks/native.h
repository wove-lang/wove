/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_TEST_NATIVE_RECORD_CALLBACKS_H
#define WOVE_TEST_NATIVE_RECORD_CALLBACKS_H
#include <stdint.h>
typedef struct fixture_record { int32_t key; int64_t stamp; } fixture_record;
static const fixture_record *fixture_left;
static const fixture_record *fixture_right;
/* Verify the receiver and its Wove helpers still use the exact original native objects. */
static inline int32_t fixture_native_identity(const fixture_record *left, const fixture_record *right) {
 return left == fixture_left && right == fixture_right ? 0 : 1;
}
/* An ordinary native value exercises local and by-value address producers independently. */
static inline fixture_record fixture_native_value(void) {
 const fixture_record value = {17, 25};
 return value;
}
/* Supply high 64-bit stamps whose low halves reverse their order, equal keys and same-object aliasing. */
static inline int32_t fixture_native_run(int32_t (*compare)(const fixture_record *, const fixture_record *)) {
 const fixture_record left = {17, INT64_C(4294967396)}, right = {25, INT64_C(8589934593)}, tied = {17, INT64_C(8589934593)};
 fixture_left = &left; fixture_right = &right;
 if (compare(&left, &right) >= 0) return 1;
 fixture_left = &right; fixture_right = &left;
 if (compare(&right, &left) <= 0) return 2;
 fixture_left = &left; fixture_right = &tied;
 if (compare(&left, &tied) >= 0) return 3;
 fixture_left = &left; fixture_right = &left;
 if (compare(&left, &left) != 0) return 4;
 fixture_left = 0; fixture_right = 0;
 return 42;
}
/* Supply high 64-bit stamps whose low halves reverse their order, equal keys and same-object aliasing. */
static inline int32_t fixture_native_erased(int32_t (*compare)(const void *, const void *)) {
 const fixture_record left = {17, INT64_C(4294967396)}, right = {25, INT64_C(8589934593)}, tied = {17, INT64_C(8589934593)};
 fixture_left = &left; fixture_right = &right;
 if (compare(&left, &right) >= 0) return 1;
 fixture_left = &right; fixture_right = &left;
 if (compare(&right, &left) <= 0) return 2;
 fixture_left = &left; fixture_right = &tied;
 if (compare(&left, &tied) >= 0) return 3;
 fixture_left = &left; fixture_right = &left;
 if (compare(&left, &left) != 0) return 4;
 fixture_left = 0; fixture_right = 0;
 return 42;
}
/* Reentry supplies distinct storage and restores the outer invocation's identity oracle. */
static inline int32_t fixture_native_nested(int32_t (*compare)(const fixture_record *, const fixture_record *)) {
 const fixture_record left = {91, INT64_C(12884901898)}, right = {91, INT64_C(17179869189)};
 const fixture_record *saved_left = fixture_left, *saved_right = fixture_right;
 fixture_left = &left; fixture_right = &right;
 const int32_t result = compare(&left, &right);
 fixture_left = saved_left; fixture_right = saved_right;
 return result < 0 ? 42 : 5;
}
#endif
