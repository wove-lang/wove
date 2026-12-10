/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0 */
#ifndef WOVE_NATIVE_FLOATING_SUBVIEWS_H
#define WOVE_NATIVE_FLOATING_SUBVIEWS_H
#include <stddef.h>
#include <stdint.h>
#if defined(FIXTURE_BUNDLED)
#include <math.h>
typedef double_t Real;
#elif defined(FIXTURE_FLOAT)
typedef float Real;
#elif defined(FIXTURE_LONG_DOUBLE)
typedef long double Real;
#elif defined(FIXTURE_INTEGER)
typedef int64_t Real;
#else
typedef double Real;
#endif
typedef size_t Count;
typedef uintptr_t Address;
/* Construct the exact native alias without changing its Wove nominal identity. */
static inline Real fixture_value(int value) { return (Real)value; }
/* Observe native values after the original source loan has ended. */
static inline int fixture_observe(Real value) { return (int)value; }
/* Four initialized cells establish both sentinel preservation and an independent original address. */
static inline Address fixture_expected(const Real *whole) {
 /* The oracle genuinely observes the complete declared whole-view extent. */
 if (whole[0] != (Real)31 || whole[3] != (Real)32) { return 0; }
 return (Address)&whole[1];
}
/* Observe the original first cell of the two-element whole-view parity control. */
static inline Address fixture_whole(const Real *whole) { return (Address)whole; }
/* The native consumer sees the original range address and unchanged logical count. */
static inline int fixture_read(const Real *data, Count count, Address expected) {
 /* Defensive status keeps a missed compiler bound fully defined. */
 if (count != 2 || (Address)data != expected) { return 17; }
 return data[0] == (Real)7 && data[1] == (Real)9 ? 42 : 18;
}
/* Mutate only the original two native cells, independently of Wove descriptor lowering. */
static inline int fixture_write(Real *data, Count count, Address expected) {
 /* Refuse bad dimensions and copied/offset backing before native memory access. */
 if (count != 2 || (Address)data != expected) { return 17; }
 data[0] = (Real)12;
 data[1] = (Real)14;
 return 42;
}
/* Permit declared native owners to be represented in check-only exclusion fixtures. */
static inline void fixture_drop(void *value) { (void)value; }
#endif
