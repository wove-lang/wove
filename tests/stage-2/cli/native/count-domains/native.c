/* Copyright (c) 2026 wove contributors
 * SPDX-License-Identifier: MIT OR Apache-2.0
 */
#include "native.h"
#include <stdio.h>
static uint32_t fixture_count_calls;
/* Supply the original invalid count with an observable once-only effect. */
int32_t fixture_count(void) { ++fixture_count_calls; return -1; }
/* Observe original count preservation and pointer identity before any permitted native access. */
int32_t fixture_pair(const unsigned char *left, const unsigned char *right, int32_t count) {
 if (left != right) return 2;
 /* Invalid original counts and zero have no pointee access. */
 if (count < 0 || count > FIXTURE_MAX) return -17;
 if (count == 0) return 7;
 if (left == NULL) return 3;
 return (int32_t)left[0] + (count > 1 ? (int32_t)left[1] : 0);
}
/* Observe how many original native count expressions ran across generated translation units. */
uint32_t fixture_calls(void) { return fixture_count_calls; }
/* Observe a count wider than the descriptor domain without reading an invalid native pointer. */
int32_t fixture_unsigned(const unsigned char *data, uint64_t count) {
 (void)data;
 return count == UINT64_MAX ? -19 : 1;
}
/* Observe high native bits beyond uintmax_t without narrowing or accessing an invalid pointer. */
int32_t fixture_wide_count(const unsigned char *data, fixture_wide count) {
 (void)data;
 return count == ((fixture_wide)1 << 100) ? -23 : 1;
}
/* Supply an original native 128-bit count independently of Wove arithmetic. */
fixture_wide fixture_huge(void) { return (fixture_wide)1 << 100; }
/* A failed original extent or selected absence check must stop before this observable native entry. */
int32_t fixture_forbidden(const unsigned char *data, int32_t count) {
 (void)data;
 (void)count;
 puts("entered forbidden native count consumer");
 return 99;
}
/* Original-zero absence stays distinct even when a native no-access interval is also authored. */
int32_t fixture_original_zero(const unsigned char *data, int32_t count) {
 (void)data;
 return count == 0 ? 7 : -17;
}
/* An unconditional native absence promise is independent of the selected array access interval. */
int32_t fixture_nullable(const unsigned char *data, int32_t count) {
 return data == NULL && count == 2 ? 42 : 1;
}
/* Supply an ordinary scalar call for the orphan-domain rejection control. */
int32_t fixture_scalar(int32_t count) { return count; }
/* Preserve the original pointer-shaped count contract for its declaration rejection. */
int32_t fixture_reference(unsigned char *data, int32_t *count) { (void)data; return *count; }
/* An indeterminate runtime limit must not become an outside-domain access exemption. */
int32_t fixture_runtime_limit(void) { return -1; }
