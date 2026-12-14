// Copyright (c) 2026 wove contributors
// SPDX-License-Identifier: MIT OR Apache-2.0
#ifndef WOVE_TYPED_APPEND_FIXTURE_H
#define WOVE_TYPED_APPEND_FIXTURE_H
#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

static uintptr_t expected_destination;
static uintptr_t expected_source;
static uint64_t expected_count;
static unsigned effects;

// Capture the original subview addresses and native count without retaining a language loan.
static inline void append_prepare(const int32_t *destination, size_t destination_count,
 const int32_t *source, size_t source_count, uint64_t count) {
 (void)destination_count; (void)source_count;
 expected_destination = (uintptr_t)destination; expected_source = (uintptr_t)source;
 expected_count = count; effects = 0; errno = 73;
}

// Expose destination and source index evaluation once, in authored argument order.
static inline uint32_t append_index(uint32_t ordinal) {
 static const char labels[] = "DS";
 // Incorrect duplication or reordering must fail independently of the copied contents.
 if (ordinal != effects || ordinal > 1) { abort(); }
 ++effects; (void)putchar(labels[ordinal]); return 1;
}

// The count effect completes before destination termination or source-prefix checks.
static inline uint64_t append_count_value(uint64_t count) {
 // Both original subview effects must have completed exactly once.
 if (effects != 2) { abort(); }
 ++effects; (void)putchar('C'); return count;
}

// Append only after generic bounds have admitted the unchanged native arguments.
static inline int32_t *append_counted(int32_t *destination, const int32_t *source, uint64_t count) {
 (void)putchar('N');
 // Native addresses, count, argument effects and errno are independent witnesses.
 if ((uintptr_t)destination != expected_destination || (uintptr_t)source != expected_source ||
  count != expected_count || effects != 3 || errno != 73) { abort(); }
 size_t end = 0;
 // The destination terminator is part of the original initialized storage.
 while (destination[end] != 0) { ++end; }
 uint64_t copied = 0;
 // The original count permits a nonterminated source exactly at the copied prefix.
 while (copied < count && source[copied] != 0) {
  destination[end++] = source[copied++];
 }
 destination[end] = 0;
 return destination;
}

// Unbounded native input uses the same original pointer witness and observable call entry.
static inline int32_t *append_unbounded(int32_t *destination, const int32_t *source, uint64_t marker) {
 return append_counted(destination, source, marker);
}

// Negative counted calls must fail at the count argument before entering native code.
static inline int32_t *append_signed(int32_t *destination, const int32_t *source, int64_t count) {
 (void)destination; (void)source; (void)count; abort();
}

// A source-before-destination signature shares one original prefix across two writable views.
static inline int32_t append_pair(const int32_t *source, int32_t *first, int32_t *second, uint64_t count) {
 // Canonical wide integer equality, rather than a byte zero, determines the source prefix.
 if (source[0] != 65536 || source[1] != 0 || count != UINT64_MAX || first == second) { abort(); }
 first[1] = source[0]; first[2] = 0; second[0] = source[0]; second[1] = 0;
 return 42;
}

// Native integer element identity keeps its own typed zero test and original native size count.
static inline int32_t append_wide(wchar_t *destination, const wchar_t *source, size_t count) {
 // Nonzero wide values containing zero bytes cannot terminate either original prefix.
 if (destination[0] != (wchar_t)32768 || source[0] != (wchar_t)65536 || source[1] != 0 || count != SIZE_MAX) {
  return 1;
 }
 destination[1] = source[0]; destination[2] = 0;
 return 42;
}

// A copied scoped result retains only its declared destination lender and unchanged errno.
static inline int32_t append_observe(int32_t *result) {
 return (uintptr_t)result == expected_destination && errno == 73 ? 42 : 1;
}
#endif
