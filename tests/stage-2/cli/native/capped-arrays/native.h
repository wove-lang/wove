// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_CAPPED_ARRAY_NATIVE_H
#define WOVE_CAPPED_ARRAY_NATIVE_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
static double *cap_original;
static int64_t cap_requested;
static unsigned cap_order;
static bool cap_failing;
// Record original backing and reset observations for one complete call.
static inline void cap_capture(const double *data) { cap_original = (double *)data; cap_order = 0; }
// Make a forbidden native entry distinguishable from the expected pre-call trap.
static inline void cap_failure(void) { cap_failing = true; }
// Capture the original count once before the later native argument effect.
static inline int64_t cap_count(int64_t count) {
 cap_order = cap_order * 10 + 1; cap_requested = count;
 if (cap_failing) { puts("count"); }
 return count;
}
// Prove later operands run before access validation and before native entry.
static inline int cap_tail(void) {
 cap_order = cap_order * 10 + 2;
 if (cap_failing) { puts("tail"); }
 return 42;
}
// Consume exactly the authored maximum possible prefix and preserve the original count and pointer.
static inline int cap_write(double *data, int64_t count, int tail) {
 if (cap_failing) { fputs("unexpected native entry\n", stderr); abort(); }
 if (cap_order != 12 || count != cap_requested || data != cap_original || tail != 42) { return 1; }
 int64_t accessed = count < 0 || count > 3 ? 3 : count;
 for (int64_t i = 0; i < accessed; ++i) { data[i] = 42.5; }
 return 42;
}
// High unsigned bits must cap before descriptor narrowing and reach the original native parameter intact.
static inline int cap_wide(const double *data, uint64_t count) {
 return data == cap_original && count == UINT64_MAX && data[2] == 42.5 ? 42 : 1;
}
__extension__ typedef unsigned __int128 CapUInt128;
// A high bit above uintmax_t must be capped before conversion and remain present at native entry.
static inline int cap_huge(const double *data, CapUInt128 count) {
 return data == cap_original && count == ((CapUInt128)1 << 100) && data[2] == 42.5 ? 42 : 1;
}
// Exercise a native size alias independently from builtin integer spelling.
static inline int cap_native(const double *data, size_t count) {
 return data == cap_original && count == SIZE_MAX && data[2] == 42.5 ? 42 : 1;
}
// A zero access maximum never promises initialization or rewrites a negative request.
static inline int cap_zero(double *data, int64_t count) { (void)data; return count == INT64_MIN ? 42 : 1; }
// Conditional absence is checked against the original count rather than the capped access requirement.
static inline int cap_nullable(double *data, int64_t count) {
 if (data != NULL || count != 0) { fputs("unexpected native entry\n", stderr); abort(); }
 return 42;
}
// Unconditional native nullability remains a separate authored promise from present-view access.
static inline int cap_absent(double *data, int64_t count) { return data == NULL && count == -1 ? 42 : 1; }
#endif
