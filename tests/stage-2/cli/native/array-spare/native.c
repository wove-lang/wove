// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#include "native.h"
#include <stdio.h>
#include <stdlib.h>
static uintptr_t original_data;
static uintptr_t original_count;
// Retain address bits to compare actual native operands without retaining a Wove loan.
void capture(const int32_t *data, const size_t *count) {
 original_data = (uintptr_t)data;
 original_count = (uintptr_t)count;
}
// Make original WIDTH evaluation visible before every bound failure and native entry.
size_t width(bool invalid) { putchar('W'); return invalid ? 0 : sizeof(int32_t); }
// Make by-value COUNT evaluation visible once before the same prefix and spare checks.
uint64_t count_value(void) { putchar('C'); return 2; }
// Append only inside the original initialized spare slot and mutate the caller's original count.
int32_t append_one(int32_t *data, size_t *count, size_t size) {
 putchar('E');
 if ((uintptr_t)data != original_data || (uintptr_t)count != original_count || size != sizeof *data) { abort(); }
 if (*count != 0 && *count != 2) { abort(); }
 data[*count] = 42;
 ++*count;
 return 42;
}
// Observe two initialized spare elements without resizing or replacing the original view.
int32_t inspect_two(int32_t *data, uint64_t count) {
 putchar('E');
 if ((uintptr_t)data != original_data || count != 2 || data[2] != 99 || data[3] != 98) { abort(); }
 return 42;
}
// A zero margin retains the original full-prefix admission and actual native count.
int32_t inspect_zero(int32_t *data, uint32_t count) {
 putchar('E');
 if ((uintptr_t)data != original_data || count != 2 || data[0] != 7 || data[1] != -2) { abort(); }
 return 42;
}
// Every negative-count control must trap before the native function can execute.
int32_t signed_count(int32_t *data, int64_t *count) { (void)data; (void)count; abort(); }
// An overflowing count-plus-margin shortcut must never admit this call.
int32_t huge_spare(int32_t *data, uint32_t count) { (void)data; (void)count; abort(); }
